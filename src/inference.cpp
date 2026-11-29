#include "inference.hpp"

#include "Printer.H"

#include <set>
#include <stdexcept>

namespace stella {

namespace {

std::string sourceText(const Expr& expression) {
  PrintAbsyn printer;
  // BNFC visitors take a mutable pointer even when printing a read-only AST.
  std::unique_ptr<char[]> text(printer.print(const_cast<Expr*>(&expression)));
  return text.get();
}

bool occurs(size_t variable, const Type& type, std::set<const void*>& seen) {
  if (const auto* id = type.inferenceId()) return *id == variable;
  const void* key = type.nodeIdentity();
  if (!key || !seen.insert(key).second) return false;
  return type.anyChild([&](const Type& child) { return occurs(variable, child, seen); });
}

void unify(const Type& actual, const Type& expected, const Expr& source, Substitution& solution) {
  const Type left = solution.apply(actual);
  const Type right = solution.apply(expected);
  if (left == right) return;
  if (left.inferenceId() || right.inferenceId()) {
    const Type& variable = left.inferenceId() ? left : right;
    const Type& image = left.inferenceId() ? right : left;
    std::set<const void*> seen;
    if (occurs(*variable.inferenceId(), image, seen)) {
      throw std::runtime_error("ERROR_OCCURS_CHECK_INFINITE_TYPE: " + variable.diagnosticString() +
                               " occurs in its own definition for expression " + sourceText(source));
    }
    solution.bind(*variable.inferenceId(), image);
    return;
  }
  if (const auto* tuple = left.asTuple(); tuple && right.asTuple() && tuple->size() == right.asTuple()->size()) {
    for (size_t i = 0; i < tuple->size(); ++i) unify((*tuple)[i], (*right.asTuple())[i], source, solution);
    return;
  }
  if (left.asSum() && right.asSum()) {
    unify(left.asSum()->left, right.asSum()->left, source, solution);
    unify(left.asSum()->right, right.asSum()->right, source, solution);
    return;
  }
  if (left.listElement() && right.listElement()) {
    unify(*left.listElement(), *right.listElement(), source, solution);
    return;
  }
  if (const auto* fields = left.asRecord(); fields && right.asRecord() && fields->size() == right.asRecord()->size()) {
    bool sameLabels = true;
    for (const auto& field : *fields) if (!right.asRecord()->count(field.first)) sameLabels = false;
    if (sameLabels) {
      for (const auto& [name, type] : *fields) unify(type, right.asRecord()->at(name), source, solution);
      return;
    }
  }
  const auto* a = left.asFunction();
  const auto* b = right.asFunction();
  if (a && b && a->parameters.size() == b->parameters.size()) {
    for (size_t i = 0; i < a->parameters.size(); ++i) unify(a->parameters[i], b->parameters[i], source, solution);
    unify(a->result, b->result, source, solution);
    return;
  }
  throw std::runtime_error("ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION: cannot unify expected " + right.diagnosticString() +
                           " with actual " + left.diagnosticString() + " for expression " + sourceText(source));
}

// Delay selecting from an unknown record until its full shape is known.
// Repeated selections of the same field must share their result type.
void resolveFields(std::vector<const Constraint*>& pending, Substitution& solution) {
  bool changed;
  do {
    changed = false;
    std::map<std::pair<size_t, std::string>, Type> selections;
    for (auto it = pending.begin(); it != pending.end();) {
      const Constraint& c = **it;
      const Type receiver = solution.apply(c.actual);
      if (const auto* id = receiver.inferenceId()) {
        auto [previous, inserted] = selections.emplace(std::make_pair(*id, *c.field), c.expected);
        if (inserted) { ++it; continue; }
        unify(c.expected, previous->second, c.source, solution);
      } else {
        unify(receiver.recordField(*c.field), c.expected, c.source, solution);
      }
      it = pending.erase(it);
      changed = true;
    }
  } while (changed && !pending.empty());
}

} // namespace

Substitution Inference::solve() const {
  Substitution solution;
  std::vector<const Constraint*> pending;
  for (const auto& c : constraints_) {
    if (c.field) pending.push_back(&c);
    else unify(c.actual, c.expected, c.source, solution);
    if (!pending.empty()) resolveFields(pending, solution);
  }
  while (!pending.empty()) {
    const auto& first = *pending.front();
    const Type receiver = solution.apply(first.actual);
    Type::Record fields;
    for (const auto* c : pending) {
      if (solution.apply(c->actual) == receiver) fields.emplace(*c->field, c->expected);
    }
    unify(receiver, Type::record(std::move(fields)), first.source, solution);
    resolveFields(pending, solution);
  }
  return solution;
}

Type Substitution::apply(const Type& type) const {
  if (images_.empty()) return type;
  std::map<const void*, Type> cache;
  return apply(type, cache);
}

Type Substitution::apply(const Type& type, std::map<const void*, Type>& cache) const {
  if (const auto* id = type.inferenceId()) {
    const auto it = images_.find(*id);
    return it == images_.end() ? type : it->second;
  }
  const auto* key = type.nodeIdentity();
  if (!key) return type;
  const auto it = cache.find(key);
  if (it != cache.end()) return it->second;
  const Type result = type.mapChildren([&](const Type& child) { return apply(child, cache); });
  cache.emplace(key, result);
  return result;
}

void Substitution::bind(size_t variable, const Type& type) {
  if (images_.count(variable)) throw std::logic_error("variable is already bound");
  const Type image = apply(type);
  if (image == Type::inferenceVariable(variable)) return;
  Substitution next;
  next.images_.emplace(variable, image);
  for (auto& entry : images_) entry.second = next.apply(entry.second);
  images_.emplace(variable, image);
}

}
