#include "type.hpp"

#include <algorithm>
#include <limits>
#include <set>
#include <stdexcept>
#include <utility>

namespace stella {

Type Type::universal(std::vector<Type> parameters, const Type& body) {
  return Type(std::make_shared<const Universal>(Universal{std::move(parameters), body}));
}

const Type::Universal* Type::asUniversal() const {
  const auto* value = std::get_if<std::shared_ptr<const Universal>>(&value_);
  return value ? value->get() : nullptr;
}

namespace {

using Replacements = std::map<const std::string*, Type>;

using NameSet = std::set<std::string>;
using RewriteCache = std::map<const void*, Type>;

void collectNames(const Type& type, NameSet& names, std::set<const void*>& seen) {
  if (const auto* name = type.parameterId()) names.insert(*name);
  const void* node = type.nodeIdentity();
  if (!node || !seen.insert(node).second) return;
  if (const auto* q = type.asUniversal()) {
    for (const auto& parameter : q->parameters) names.insert(*parameter.parameterId());
  }
  type.anyChild([&](const Type& child) {
    collectNames(child, names, seen);
    return false;
  });
}

Type replaceParameters(const Type& type, const Replacements& replacements, const NameSet& argumentNames,
                       NameSet& usedNames, RewriteCache& cache) {
  if (const auto* id = type.parameterId()) {
    const auto it = replacements.find(id);
    return it == replacements.end() ? type : it->second;
  }
  const void* node = type.nodeIdentity();
  if (!node) return type;
  const auto cached = cache.find(node);
  if (cached != cache.end()) return cached->second;

  Type result = type;
  if (const auto* nested = type.asUniversal()) {
    auto visible = replacements;
    auto parameters = nested->parameters;
    for (auto& parameter : parameters) {
      const auto* old = parameter.parameterId();
      std::string name = *old;
      if (argumentNames.count(name)) {
        size_t suffix = 0;
        do { name = *old + "_" + std::to_string(++suffix); } while (usedNames.count(name));
        usedNames.insert(name);
      }
      parameter = Type::parameter(name);
      visible.insert_or_assign(old, parameter);
    }
    RewriteCache bodyCache;
    const Type body = replaceParameters(nested->body, visible, argumentNames, usedNames, bodyCache);
    result = Type::universal(std::move(parameters), body);
  } else {
    result = type.mapChildren([&](const Type& child) {
      return replaceParameters(child, replacements, argumentNames, usedNames, cache);
    });
  }
  cache.emplace(node, result);
  return result;
}

} // namespace

Type Type::Universal::instantiate(const std::vector<Type>& arguments) const {
  if (arguments.size() != parameters.size()) throw std::invalid_argument("incorrect universal arity");
  if (arguments.empty()) return body;
  Replacements replacements;
  NameSet argumentNames;
  std::set<const void*> seen;
  for (size_t i = 0; i < arguments.size(); ++i) {
    replacements.emplace(parameters[i].parameterId(), arguments[i]);
    collectNames(arguments[i], argumentNames, seen);
  }
  NameSet usedNames = argumentNames;
  collectNames(body, usedNames, seen);
  RewriteCache cache;
  return replaceParameters(body, replacements, argumentNames, usedNames, cache);
}

const Type::Function* Type::asFunction() const {
  const auto* function = std::get_if<FunctionPtr>(&value_);
  return function ? function->get() : nullptr;
}

Type::Type(Value value) : value_(std::move(value)) {}

Type Type::variant(Alternatives alternatives) {
  return Type(std::make_shared<const Alternatives>(std::move(alternatives)));
}

const Type::Alternatives* Type::asVariant() const {
  const auto* variant = std::get_if<VariantPtr>(&value_);
  return variant ? variant->get() : nullptr;
}

Type Type::sum(const Type& left, const Type& right) {
  return Type(std::make_shared<const Sum>(Sum{left, right}));
}

const Type::Sum* Type::asSum() const {
  const auto* sum = std::get_if<SumPtr>(&value_);
  return sum ? sum->get() : nullptr;
}

Type Type::record(Record fields) {
  return Type(std::make_shared<const Record>(std::move(fields)));
}

const Type::Record* Type::asRecord() const {
  const auto* record = std::get_if<RecordPtr>(&value_);
  return record ? record->get() : nullptr;
}

Type Type::recordField(const std::string& name) const {
  const auto* fields = asRecord();
  if (!fields) {
    throw std::runtime_error("ERROR_NOT_A_RECORD: cannot select a field from " + diagnosticString());
  }
  const auto field = fields->find(name);
  if (field == fields->end()) {
    throw std::runtime_error("ERROR_UNEXPECTED_FIELD_ACCESS: no field " + name);
  }
  return field->second;
}

Type Type::reference(const Type& element) {
  return Type(Reference{std::make_shared<const Type>(element)});
}

const Type* Type::referent() const {
  const auto* ref = std::get_if<Reference>(&value_);
  return ref ? ref->element.get() : nullptr;
}

Type Type::list(const Type& element) {
  return Type(std::make_shared<const Type>(element));
}

const Type* Type::listElement() const {
  const auto* element = std::get_if<ListPtr>(&value_);
  return element ? element->get() : nullptr;
}

Type Type::tuple(Tuple elements) {
  return Type(std::make_shared<const Tuple>(std::move(elements)));
}

const Type::Tuple* Type::asTuple() const {
  const auto* tuple = std::get_if<TuplePtr>(&value_);
  return tuple ? tuple->get() : nullptr;
}

Type Type::top() { return Type(Primitive::Top); }
Type Type::bottom() { return Type(Primitive::Bottom); }
Type Type::parameter(const std::string& name) { return Type(std::make_shared<const std::string>(name)); }
const std::string* Type::parameterId() const {
  const auto* parameter = std::get_if<std::shared_ptr<const std::string>>(&value_);
  return parameter ? parameter->get() : nullptr;
}
Type Type::inferenceVariable(size_t id) { return Type(id); }
const size_t* Type::inferenceId() const { return std::get_if<size_t>(&value_); }
Type Type::nat() { return Type(Primitive::Nat); }
Type Type::unit() { return Type(Primitive::Unit); }
Type Type::boolean() { return Type(Primitive::Bool); }

Type Type::function(const Type& parameter, const Type& result) {
  return function(std::vector<Type>{parameter}, result);
}

Type Type::function(std::vector<Type> parameters, const Type& result) {
  return Type(std::make_shared<const Function>(Function{std::move(parameters), result}));
}

bool Type::operator==(const Type& other) const {
  ComparedNodes compared;
  return equals(other, compared);
}

bool Type::equals(const Type& other, ComparedNodes& compared) const {
  if (value_ == other.value_) return true;
  if (value_.index() != other.value_.index()) return false;
  const void* node = nodeIdentity();
  if (!node) return false;
  if (!compared[node].insert(other.nodeIdentity()).second) return true;

  const auto sameSequence = [&](const std::vector<Type>& a, const std::vector<Type>& b) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i) if (!a[i].equals(b[i], compared)) return false;
    return true;
  };
  if (const auto* q = asUniversal()) {
    const auto* rhs = other.asUniversal();
    if (q->parameters.size() != rhs->parameters.size()) return false;
    std::vector<Type> common;
    for (const auto& p : q->parameters) common.push_back(parameter(*p.parameterId()));
    // Newly opened bodies have their own lifetime and comparison cache.
    return q->instantiate(common) == rhs->instantiate(common);
  }
  if (const auto* element = referent()) return element->equals(*other.referent(), compared);
  if (const auto* element = listElement()) return element->equals(*other.listElement(), compared);
  if (const auto* tuple = asTuple()) return sameSequence(*tuple, *other.asTuple());
  if (const auto* s = asSum()) {
    return s->left.equals(other.asSum()->left, compared) && s->right.equals(other.asSum()->right, compared);
  }
  if (const auto* fields = asRecord()) {
    const auto& rhs = *other.asRecord();
    if (fields->size() != rhs.size()) return false;
    for (const auto& [name, value] : *fields) {
      const auto it = rhs.find(name);
      if (it == rhs.end() || !value.equals(it->second, compared)) return false;
    }
    return true;
  }
  if (const auto* tags = asVariant()) {
    const auto& rhs = *other.asVariant();
    if (tags->size() != rhs.size()) return false;
    for (const auto& [name, value] : *tags) {
      const auto it = rhs.find(name);
      if (it == rhs.end() || value.has_value() != it->second.has_value()) return false;
      if (value && !value->equals(*it->second, compared)) return false;
    }
    return true;
  }
  const auto* fn = asFunction();
  return sameSequence(fn->parameters, other.asFunction()->parameters) && fn->result.equals(other.asFunction()->result, compared);
}

const void* Type::nodeIdentity() const {
  if (auto p = asUniversal()) return p;
  if (auto p = asFunction()) return p;
  if (auto p = asTuple()) return p;
  if (auto p = asRecord()) return p;
  if (auto p = asSum()) return p;
  if (auto p = asVariant()) return p;
  if (auto p = listElement()) return p;
  return referent();
}

bool Type::anyChild(const std::function<bool(const Type&)>& predicate) const {
  if (const auto* q = asUniversal()) return predicate(q->body);
  if (const auto* fn = asFunction()) {
    return std::any_of(fn->parameters.begin(), fn->parameters.end(), predicate) || predicate(fn->result);
  }
  if (const auto* tuple = asTuple()) return std::any_of(tuple->begin(), tuple->end(), predicate);
  if (const auto* fields = asRecord()) {
    for (const auto& field : *fields) if (predicate(field.second)) return true;
  }
  if (const auto* tags = asVariant()) {
    for (const auto& tag : *tags) if (tag.second && predicate(*tag.second)) return true;
  }
  if (const auto* s = asSum()) return predicate(s->left) || predicate(s->right);
  if (const auto* element = listElement()) return predicate(*element);
  if (const auto* element = referent()) return predicate(*element);
  return false;
}

Type Type::mapChildren(const std::function<Type(const Type&)>& transform) const {
  if (const auto* q = asUniversal()) return universal(q->parameters, transform(q->body));
  if (const auto* fn = asFunction()) {
    auto parameters = fn->parameters;
    for (auto& t : parameters) t = transform(t);
    return function(std::move(parameters), transform(fn->result));
  }
  if (const auto* fields = asTuple()) {
    auto result = *fields;
    for (auto& t : result) t = transform(t);
    return tuple(std::move(result));
  }
  if (const auto* fields = asRecord()) {
    auto result = *fields;
    for (auto& field : result) field.second = transform(field.second);
    return record(std::move(result));
  }
  if (const auto* tags = asVariant()) {
    auto result = *tags;
    for (auto& tag : result) if (tag.second) tag.second = transform(*tag.second);
    return variant(std::move(result));
  }
  if (const auto* s = asSum()) return sum(transform(s->left), transform(s->right));
  if (const auto* t = listElement()) return list(transform(*t));
  if (const auto* t = referent()) return reference(transform(*t));
  return *this;
}

bool Type::isSubtypeOf(const Type& other) const {
  if (*this == other || *this == bottom() || other == top()) return true;
  // Mutable references support both reads and writes. Only the equality
  // case above relates two reference types in this type language.
  if (const auto* fields = asRecord()) {
    const auto* required = other.asRecord();
    if (!required) return false;
    for (const auto& [name, type] : *required) {
      const auto it = fields->find(name);
      if (it == fields->end() || !it->second.isSubtypeOf(type)) return false;
    }
    return true;
  }
  if (const auto* tags = asVariant()) {
    const auto* allowed = other.asVariant();
    if (!allowed) return false;
    for (const auto& [label, payload] : *tags) {
      const auto it = allowed->find(label);
      if (it == allowed->end() || payload.has_value() != it->second.has_value()) return false;
      if (payload && !payload->isSubtypeOf(*it->second)) return false;
    }
    return true;
  }
  if (const auto* tuple = asTuple()) {
    const auto* target = other.asTuple();
    if (!target || target->size() != tuple->size()) return false;
    for (size_t i = 0; i < tuple->size(); ++i) {
      if (!(*tuple)[i].isSubtypeOf((*target)[i])) return false;
    }
    return true;
  }
  if (const auto* sum = asSum()) {
    const auto* target = other.asSum();
    return target && sum->left.isSubtypeOf(target->left) && sum->right.isSubtypeOf(target->right);
  }
  if (const auto* element = listElement()) {
    const auto* target = other.listElement();
    return target && element->isSubtypeOf(*target);
  }
  if (const auto* arrow = asFunction()) {
    const auto* target = other.asFunction();
    if (!target || target->parameters.size() != arrow->parameters.size()) return false;
    for (size_t i = 0; i < arrow->parameters.size(); ++i) {
      if (!target->parameters[i].isSubtypeOf(arrow->parameters[i])) return false;
    }
    return arrow->result.isSubtypeOf(target->result);
  }
  return false;
}

// Join (upper) and meet (lower) are dual. A function reverses the bound
// for its parameters; records and variants reverse the width rule.
std::optional<Type> Type::commonBound(const Type& other, bool upper, bool allowTop, bool allowBottom) const {
  if (isSubtypeOf(other)) return upper ? other : *this;
  if (other.isSubtypeOf(*this)) return upper ? *this : other;
  const auto fallback = [&]() -> std::optional<Type> {
    if (upper && allowTop) return top();
    if (!upper && allowBottom) return bottom();
    return std::nullopt;
  };
  const auto combine = [&](const Type& a, const Type& b) {
    return a.commonBound(b, upper, allowTop, allowBottom);
  };
  if (asRecord() && other.asRecord()) {
    Record fields = upper ? Record{} : *other.asRecord();
    for (const auto& [name, type] : *asRecord()) {
      const auto it = other.asRecord()->find(name);
      if (it == other.asRecord()->end()) {
        if (!upper) fields.emplace(name, type);
      } else if (auto bound = combine(type, it->second)) {
        fields.insert_or_assign(name, *bound);
      } else if (!upper) return fallback();
    }
    return record(std::move(fields));
  }
  if (asVariant() && other.asVariant()) {
    Alternatives tags = upper ? *other.asVariant() : Alternatives{};
    for (const auto& [label, payload] : *asVariant()) {
      const auto it = other.asVariant()->find(label);
      if (it == other.asVariant()->end()) {
        if (upper) tags.emplace(label, payload);
      } else if (!payload && !it->second) {
        tags.emplace(label, std::nullopt);
      } else {
        auto bound = payload && it->second ? combine(*payload, *it->second) : std::nullopt;
        if (bound) tags.insert_or_assign(label, *bound);
        else if (upper) return fallback();
      }
    }
    return variant(std::move(tags));
  }
  if (asTuple() && other.asTuple() && asTuple()->size() == other.asTuple()->size()) {
    Tuple fields;
    for (size_t i = 0; i < asTuple()->size(); ++i) {
      auto field = combine((*asTuple())[i], (*other.asTuple())[i]);
      if (!field) return fallback();
      fields.push_back(*field);
    }
    return tuple(std::move(fields));
  }
  if (asSum() && other.asSum()) {
    const auto left = combine(asSum()->left, other.asSum()->left);
    const auto right = combine(asSum()->right, other.asSum()->right);
    if (left && right) return sum(*left, *right);
  }
  if (listElement() && other.listElement()) {
    if (auto element = combine(*listElement(), *other.listElement())) return list(*element);
  }
  const auto* a = asFunction();
  const auto* b = other.asFunction();
  if (a && b && a->parameters.size() == b->parameters.size()) {
    std::vector<Type> parameters;
    for (size_t i = 0; i < a->parameters.size(); ++i) {
      auto param = a->parameters[i].commonBound(b->parameters[i], !upper, allowTop, allowBottom);
      if (!param) return fallback();
      parameters.push_back(*param);
    }
    if (auto result = combine(a->result, b->result)) return function(std::move(parameters), *result);
  }
  return fallback();
}

std::string Type::toString() const {
  return toString(std::numeric_limits<size_t>::max());
}

std::string Type::diagnosticString() const {
  return toString(64);
}

std::string Type::toString(size_t maxNodes) const {
  return render(maxNodes);
}

std::string Type::render(size_t& remaining) const {
  if (!remaining) return "...";
  --remaining;
  if (const auto* q = asUniversal()) {
    std::string result = "forall ";
    for (size_t i = 0; i < q->parameters.size(); ++i) {
      if (i) result += ", ";
      if (!remaining) { result += "..."; break; }
      result += q->parameters[i].render(remaining);
    }
    return result + ". " + q->body.render(remaining);
  }
  if (const auto* name = parameterId()) return *name;
  if (const auto* id = inferenceId()) return "?T" + std::to_string(*id);
  const auto operand = [&](const Type& type) {
    auto text = type.render(remaining);
    if (type.asSum() || type.asFunction() || type.asUniversal()) return "(" + text + ")";
    return text;
  };
  if (const auto* element = referent()) return "&" + operand(*element);
  if (const auto* element = listElement()) return "[" + element->render(remaining) + "]";
  if (const auto* sum = asSum()) {
    const auto left = operand(sum->left);
    return left + " + " + operand(sum->right);
  }
  if (const auto* primitive = std::get_if<Primitive>(&value_)) {
    switch (*primitive) {
      case Primitive::Nat: return "Nat";
      case Primitive::Bool: return "Bool";
      case Primitive::Top: return "Top";
      case Primitive::Bottom: return "Bot";
      case Primitive::Unit: return "Unit";
    }
  }
  if (const auto* tuple = asTuple()) {
    std::string result = "{";
    for (size_t i = 0; i < tuple->size(); ++i) {
      if (i) result += ", ";
      if (!remaining) { result += "..."; break; }
      result += (*tuple)[i].render(remaining);
    }
    return result + "}";
  }
  if (const auto* alternatives = asVariant()) {
    std::string result = "<|";
    for (const auto& [name, payload] : *alternatives) {
      if (result.size() > 2) result += ", ";
      if (!remaining) { result += "..."; break; }
      result += name;
      if (payload) result += " : " + payload->render(remaining);
      else --remaining;
    }
    return result + "|>";
  }
  if (const auto* fields = asRecord()) {
    std::string result = "{";
    for (auto it = fields->begin(); it != fields->end(); ++it) {
      if (it != fields->begin()) result += ", ";
      if (!remaining) { result += "..."; break; }
      result += it->first + " : " + it->second.render(remaining);
    }
    return result + "}";
  }
  const auto& function = *std::get<FunctionPtr>(value_);
  std::string result = "fn(";
  for (size_t i = 0; i < function.parameters.size(); ++i) {
    if (i) result += ", ";
    if (!remaining) { result += "..."; break; }
    result += function.parameters[i].render(remaining);
  }
  return result + ") -> " + function.result.render(remaining);
}

}
