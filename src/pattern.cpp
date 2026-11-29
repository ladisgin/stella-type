#include "pattern.hpp"

#include "program.hpp"

#include <algorithm>
#include <stdexcept>

namespace stella {
namespace {

[[noreturn]] void mismatch(const Type& subject) {
  throw std::runtime_error("ERROR_UNEXPECTED_PATTERN_FOR_TYPE: pattern does not match " + subject.diagnosticString());
}

using Row = std::vector<CheckedPattern>;
using Matrix = std::vector<Row>;
using Form = CheckedPattern::Form;

bool covers(const Matrix& rows);

bool wildcard(const CheckedPattern& p) {
  return p.form == Form::Constructor && p.tag.empty() && !p.castTarget;
}

CheckedPattern everyElement(CheckedPattern element) {
  if (covers({{element}})) return {};
  return {"", 0, {std::move(element)}, std::nullopt, Form::EveryElement};
}

CheckedPattern naturalLiteral(int value) {
  if (value == 0) return {"zero", 2, {}};
  return {"succ", 2, {}, value};
}

// A cast may cover several constructors (e.g. a subset of variant tags).
// An empty choice contributes no statically guaranteed coverage.
CheckedPattern choice(Row options = {}) {
  return {"", 0, std::move(options), std::nullopt, Form::Choice};
}

bool containsCast(const CheckedPattern& pattern) {
  return pattern.castTarget || std::any_of(pattern.children.begin(), pattern.children.end(), containsCast);
}

Row constructorFields(const CheckedPattern& pattern) {
  if (pattern.positiveLiteral) {
    const int value = *pattern.positiveLiteral;
    return {naturalLiteral(value < 0 ? value : value - 1)};
  }
  return pattern.children;
}

// Both restrictions describe constructors of the same original subject.
CheckedPattern intersect(const CheckedPattern& a, const CheckedPattern& b) {
  if (a.form == Form::Choice) {
    Row options;
    for (const auto& option : a.children) options.push_back(intersect(option, b));
    return choice(std::move(options));
  }
  if (b.form == Form::Choice) return intersect(b, a);
  if (wildcard(a)) return b;
  if (wildcard(b)) return a;
  if (a.form == Form::EveryElement) {
    if (b.form == Form::EveryElement) return everyElement(intersect(a.children.front(), b.children.front()));
    if (b.tag == "nil") return b;
    return {"cons", 2, {intersect(a.children.front(), b.children[0]), intersect(a, b.children[1])}};
  }
  if (b.form == Form::EveryElement) return intersect(b, a);
  if (a.tag != b.tag) return choice();
  if (a.positiveLiteral && b.positiveLiteral) return a.positiveLiteral == b.positiveLiteral ? a : choice();
  const auto left = constructorFields(a);
  const auto right = constructorFields(b);
  CheckedPattern result{a.tag, a.alternatives, {}};
  for (size_t i = 0; i < left.size(); ++i) result.children.push_back(intersect(left[i], right[i]));
  return result;
}

CheckedPattern castCoverage(const CheckedPattern& inner, const Type& source, const Type& target, bool subtyping) {
  if (source == target && !containsCast(inner)) return inner;
  const bool total = source == target || (subtyping && source.isSubtypeOf(target));
  if (inner.castTarget) {
    auto covered = castCoverage(inner.children.front(), source, *inner.castTarget, subtyping);
    if (total) return covered;
    return intersect(castCoverage({}, source, target, subtyping), covered);
  }
  const bool any = wildcard(inner);
  if (any && total) return {};
  if (source == Type::nat() && source == target && inner.tag == "succ") {
    return {"succ", 2, {castCoverage(inner.children.front(), source, target, subtyping)}};
  }
  if (source.asVariant() && target.asVariant()) {
    Row options;
    for (const auto& [label, payload] : *source.asVariant()) {
      if (!any && inner.tag != label) continue;
      const auto it = target.asVariant()->find(label);
      if (it == target.asVariant()->end() || payload.has_value() != it->second.has_value()) continue;
      CheckedPattern tag{label, source.asVariant()->size(), {}};
      if (payload) tag.children.push_back(castCoverage(any ? CheckedPattern{} : inner.children.front(),
                                                      *payload, *it->second, subtyping));
      options.push_back(std::move(tag));
    }
    return choice(std::move(options));
  }
  if (source.asRecord() && target.asRecord()) {
    CheckedPattern record{"record", 1, Row(source.asRecord()->size())};
    size_t i = 0;
    for (const auto& [label, type] : *target.asRecord()) {
      const auto field = source.asRecord()->find(label);
      if (field == source.asRecord()->end()) return choice();
      const auto index = std::distance(source.asRecord()->begin(), field);
      record.children[index] = castCoverage(any ? CheckedPattern{} : inner.children[i],
                                            field->second, type, subtyping);
      ++i;
    }
    return record;
  }
  if (source.asTuple() && target.asTuple() && source.asTuple()->size() == target.asTuple()->size()) {
    CheckedPattern tuple{"tuple", 1, {}};
    for (size_t i = 0; i < source.asTuple()->size(); ++i) {
      tuple.children.push_back(castCoverage(any ? CheckedPattern{} : inner.children[i],
                                            (*source.asTuple())[i], (*target.asTuple())[i], subtyping));
    }
    return tuple;
  }
  if (source.asSum() && target.asSum()) {
    Row options;
    for (bool left : {true, false}) {
      const std::string tag = left ? "inl" : "inr";
      if (!any && tag != inner.tag) continue;
      const auto& from = left ? source.asSum()->left : source.asSum()->right;
      const auto& to = left ? target.asSum()->left : target.asSum()->right;
      options.push_back({tag, 2, {castCoverage(any ? CheckedPattern{} : inner.children.front(), from, to, subtyping)}});
    }
    return choice(std::move(options));
  }
  if (source.listElement() && target.listElement()) {
    if (any) return everyElement(castCoverage({}, *source.listElement(), *target.listElement(), subtyping));
    if (inner.tag == "nil") return {"nil", 2, {}};
    return {"cons", 2, {castCoverage(inner.children[0], *source.listElement(), *target.listElement(), subtyping),
                        castCoverage(inner.children[1], source, target, subtyping)}};
  }
  return choice();
}

bool covers(const Matrix& rows) {
  if (rows.empty()) return false;
  for (const auto& row : rows) {
    if (std::all_of(row.begin(), row.end(), wildcard)) return true;
  }
  Matrix expanded;
  bool hasChoice = false;
  for (const auto& row : rows) {
    if (row.front().form == Form::Choice) {
      hasChoice = true;
      for (const auto& option : row.front().children) {
        expanded.push_back(row);
        expanded.back().front() = option;
      }
    }
  }
  if (hasChoice) {
    for (const auto& row : rows) {
      if (row.front().form != Form::Choice) expanded.push_back(row);
    }
    return covers(expanded);
  }
  const auto every = [](const Row& r) { return r.front().form == Form::EveryElement; };
  if (std::any_of(rows.begin(), rows.end(), every)) {
    // With only proper element restrictions, concatenate a counterexample
    // for each restriction to obtain one list that escapes all of them.
    const bool explicitList = std::any_of(rows.begin(), rows.end(), [](const Row& r) {
      return !r.front().tag.empty();
    });
    for (const auto& row : rows) {
      if (!every(row)) {
        expanded.push_back(row);
      } else if (explicitList) {
        expanded.push_back(row);
        expanded.back().front() = {"nil", 2, {}};
        expanded.push_back(row);
        expanded.back().front() = {"cons", 2, {row.front().children.front(), row.front()}};
      }
    }
    return covers(expanded);
  }

  // All rows have the same column types. Specializing the first column
  // exposes the fields of its constructor alongside the remaining columns.
  std::map<std::string, size_t> arities;
  size_t alternatives = 0;
  Matrix defaults;
  for (const auto& row : rows) {
    const auto& head = row.front();
    if (wildcard(head)) {
      defaults.emplace_back(row.begin() + 1, row.end());
    } else {
      arities.emplace(head.tag, head.positiveLiteral ? 1 : head.children.size());
      alternatives = head.alternatives;
    }
  }
  if (arities.empty() || arities.size() < alternatives) return covers(defaults);
  for (const auto& [tag, arity] : arities) {
    Matrix specialized;
    for (const auto& row : rows) {
      const auto& head = row.front();
      if (!wildcard(head) && head.tag != tag) continue;
      Row fields;
      if (wildcard(head)) {
        fields.resize(arity);
      } else {
        fields = constructorFields(head);
      }
      fields.insert(fields.end(), row.begin() + 1, row.end());
      specialized.push_back(std::move(fields));
    }
    if (!covers(specialized)) return false;
  }
  return true;
}

} // namespace

CheckedPattern checkPattern(const Pattern& pattern, const Type& subject,
                            std::map<std::string, Type>& bindings, const ProgramInfo& program, const TypeNames& names) {
  const bool structural = program.extensions.count("#structural-patterns");
  if (const auto* cast = dynamic_cast<const PatternCastAs*>(&pattern)) {
    if (!program.extensions.count("#type-cast-patterns")) {
      throw std::runtime_error("cast pattern requires the #type-cast-patterns extension");
    }
    const Type target = readType(*cast->type_, program, names);
    const auto inner = checkPattern(*cast->pattern_, target, bindings, program, names);
    return {"", 0, {inner}, std::nullopt, Form::Constructor, target};
  }
  if (const auto* variable = dynamic_cast<const PatternVar*>(&pattern)) {
    bindings.insert_or_assign(variable->stellaident_, subject);
    return {};
  }
  const auto child = [&](const Pattern& nested, const Type& type) {
    if (!structural && !dynamic_cast<const PatternVar*>(&nested) && !dynamic_cast<const PatternCastAs*>(&nested)) mismatch(type);
    return checkPattern(nested, type, bindings, program, names);
  };
  if (const auto* tag = dynamic_cast<const PatternVariant*>(&pattern)) {
    const auto* alternatives = subject.asVariant();
    if (!alternatives) mismatch(subject);
    const auto field = alternatives->find(tag->stellaident_);
    const auto* payload = dynamic_cast<const SomePatternData*>(tag->patterndata_);
    if (field == alternatives->end()) mismatch(subject);
    CheckedPattern result{field->first, alternatives->size(), {}};
    if (field->second) {
      if (!payload) {
        throw std::runtime_error("ERROR_UNEXPECTED_NULLARY_VARIANT_PATTERN: expected data for " + field->first);
      }
      result.children.push_back(child(*payload->pattern_, *field->second));
    } else if (payload) {
      throw std::runtime_error("ERROR_UNEXPECTED_NON_NULLARY_VARIANT_PATTERN: unexpected data for " + field->first);
    }
    return result;
  }
  if (const auto* sum = subject.asSum()) {
    if (const auto* left = dynamic_cast<const PatternInl*>(&pattern)) {
      return {"inl", 2, {child(*left->pattern_, sum->left)}};
    }
    if (const auto* right = dynamic_cast<const PatternInr*>(&pattern)) {
      return {"inr", 2, {child(*right->pattern_, sum->right)}};
    }
  }

  if (!structural) mismatch(subject);
  if (const auto* number = dynamic_cast<const PatternInt*>(&pattern)) {
    if (!(subject == Type::nat())) mismatch(subject);
    return naturalLiteral(number->integer_);
  }
  if (const auto* succ = dynamic_cast<const PatternSucc*>(&pattern)) {
    if (!(subject == Type::nat())) mismatch(subject);
    return {"succ", 2, {child(*succ->pattern_, subject)}};
  }
  if (dynamic_cast<const PatternTrue*>(&pattern) || dynamic_cast<const PatternFalse*>(&pattern)) {
    if (!(subject == Type::boolean())) mismatch(subject);
    return {dynamic_cast<const PatternTrue*>(&pattern) ? "true" : "false", 2, {}};
  }
  if (dynamic_cast<const PatternUnit*>(&pattern)) {
    if (!(subject == Type::unit())) mismatch(subject);
    return {"unit", 1, {}};
  }
  if (const auto* cons = dynamic_cast<const PatternCons*>(&pattern)) {
    const auto* element = subject.listElement();
    if (!element) mismatch(subject);
    return {"cons", 2, {child(*cons->pattern_1, *element), child(*cons->pattern_2, subject)}};
  }
  if (const auto* list = dynamic_cast<const PatternList*>(&pattern)) {
    const auto* element = subject.listElement();
    if (!element) mismatch(subject);
    Row elements;
    for (const auto* pattern : *list->listpattern_) elements.push_back(child(*pattern, *element));
    CheckedPattern tail{"nil", 2, {}};
    for (auto it = elements.rbegin(); it != elements.rend(); ++it) {
      Row fields;
      fields.push_back(std::move(*it));
      fields.push_back(std::move(tail));
      tail = {"cons", 2, std::move(fields)};
    }
    return tail;
  }
  if (const auto* tuple = dynamic_cast<const PatternTuple*>(&pattern)) {
    if (tuple->listpattern_->empty() && subject.asRecord() && subject.asRecord()->empty()) {
      return {"record", 1, {}};
    }
    const auto* fields = subject.asTuple();
    if (!fields || fields->size() != tuple->listpattern_->size()) mismatch(subject);
    CheckedPattern result{"tuple", 1, {}};
    for (size_t i = 0; i < fields->size(); ++i) {
      result.children.push_back(child(*(*tuple->listpattern_)[i], (*fields)[i]));
    }
    return result;
  }
  if (const auto* record = dynamic_cast<const PatternRecord*>(&pattern)) {
    const auto* fields = subject.asRecord();
    if (!fields) mismatch(subject);
    std::map<std::string, CheckedPattern> checked;
    for (const auto* entry : *record->listlabelledpattern_) {
      const auto& field = static_cast<const ALabelledPattern&>(*entry);
      if (!checked.try_emplace(field.stellaident_).second) {
        throw std::runtime_error("ERROR_DUPLICATE_RECORD_PATTERN_FIELDS: repeated field " + field.stellaident_);
      }
    }
    if (fields->size() != checked.size()) mismatch(subject);
    for (const auto* entry : *record->listlabelledpattern_) {
      const auto& field = static_cast<const ALabelledPattern&>(*entry);
      const auto it = fields->find(field.stellaident_);
      if (it == fields->end()) mismatch(subject);
      checked.at(field.stellaident_) = child(*field.pattern_, it->second);
    }
    CheckedPattern result{"record", 1, {}};
    for (auto& field : checked) result.children.push_back(std::move(field.second));
    return result;
  }
  mismatch(subject);
}

bool exhaustive(const std::vector<CheckedPattern>& branches, const Type& subject, bool subtyping) {
  Matrix rows;
  for (const auto& branch : branches) rows.push_back({castCoverage(branch, subject, subject, subtyping)});
  return covers(rows);
}

}
