#include "program.hpp"
#include "pattern.hpp"

#include <exception>
#include <optional>
#include <stdexcept>
#include <utility>

namespace stella {
namespace {

struct NeedsContext : std::runtime_error {
  using std::runtime_error::runtime_error;
};

void requireExtension(const ProgramInfo& program, const char* construct, const char* extension) {
  if (!program.extensions.count(extension)) {
    throw std::runtime_error(std::string(construct) + " requires the " + extension + " extension");
  }
}

void requireTuple(const ProgramInfo& program, size_t arity) {
  if (arity == 2 && program.extensions.count("#pairs")) return;
  requireExtension(program, "tuple", "#tuples");
}

// BNFC represents the empty brace spelling as a tuple in both types and expressions.
bool emptyBracesAreRecord(const ProgramInfo& program) {
  return program.extensions.count("#records") && !program.extensions.count("#tuples");
}

std::vector<Type> bindTypeNames(const ListStellaIdent& names, TypeNames& environment) {
  std::set<std::string> distinct;
  std::vector<Type> parameters;
  for (const auto& name : names) {
    if (!distinct.insert(name).second) throw std::runtime_error("duplicate type parameter " + name);
    parameters.push_back(Type::parameter(name));
    environment.insert_or_assign(name, parameters.back());
  }
  return parameters;
}

void requireArity(const ProgramInfo& program, size_t arity) {
  if (arity == 0) requireExtension(program, "nullary function", "#nullary-functions");
  if (arity > 1) requireExtension(program, "multiparameter function", "#multiparameter-functions");
}

} // namespace

Type readType(const ::Type& syntax, const ProgramInfo& program, const TypeNames& names) {
  if (const auto* ref = dynamic_cast<const TypeRef*>(&syntax)) {
    requireExtension(program, "reference type", "#references");
    return Type::reference(readType(*ref->type_, program, names));
  }
  if (dynamic_cast<const TypeTop*>(&syntax)) {
    requireExtension(program, "Top", "#top-type");
    return Type::top();
  }
  if (dynamic_cast<const TypeBottom*>(&syntax)) {
    requireExtension(program, "Bot", "#bottom-type");
    return Type::bottom();
  }
  if (dynamic_cast<const TypeAuto*>(&syntax)) {
    if (!program.inference) throw std::runtime_error("auto requires the #type-reconstruction extension");
    return program.inference->fresh();
  }
  if (const auto* name = dynamic_cast<const TypeVar*>(&syntax)) {
    if (program.extensions.count("#universal-types")) {
      const auto it = names.find(name->stellaident_);
      if (it == names.end()) throw std::runtime_error("ERROR_UNDEFINED_TYPE_VARIABLE: unbound type " + name->stellaident_);
      return it->second;
    }
    if (program.inference) return program.inference->named(name->stellaident_);
    requireExtension(program, "type variable", "#universal-types");
  }
  if (const auto* q = dynamic_cast<const TypeForAll*>(&syntax)) {
    requireExtension(program, "forall", "#universal-types");
    auto local = names;
    auto parameters = bindTypeNames(*q->liststellaident_, local);
    return Type::universal(std::move(parameters), readType(*q->type_, program, local));
  }
  if (const auto* list = dynamic_cast<const TypeList*>(&syntax)) {
    requireExtension(program, "list type", "#lists");
    return Type::list(readType(*list->type_, program, names));
  }
  if (const auto* variant = dynamic_cast<const TypeVariant*>(&syntax)) {
    requireExtension(program, "variant type", "#variants");
    Type::Alternatives alternatives;
    for (const auto* entry : *variant->listvariantfieldtype_) {
      const auto& field = static_cast<const AVariantFieldType&>(*entry);
      if (alternatives.count(field.stellaident_)) {
        throw std::runtime_error("ERROR_DUPLICATE_VARIANT_TYPE_FIELDS: repeated label " + field.stellaident_);
      }
      const auto* payload = dynamic_cast<const SomeTyping*>(field.optionaltyping_);
      if (payload) {
        alternatives.emplace(field.stellaident_, readType(*payload->type_, program, names));
      } else {
        requireExtension(program, "nullary label", "#nullary-variant-labels");
        alternatives.emplace(field.stellaident_, std::nullopt);
      }
    }
    return Type::variant(std::move(alternatives));
  }
  if (const auto* sum = dynamic_cast<const TypeSum*>(&syntax)) {
    requireExtension(program, "sum type", "#sum-types");
    const Type left = readType(*sum->type_1, program, names);
    return Type::sum(left, readType(*sum->type_2, program, names));
  }
  if (const auto* record = dynamic_cast<const TypeRecord*>(&syntax)) {
    requireExtension(program, "record", "#records");
    Type::Record fields;
    for (const auto* entry : *record->listrecordfieldtype_) {
      const auto& field = static_cast<const ARecordFieldType&>(*entry);
      if (fields.count(field.stellaident_)) {
        throw std::runtime_error("ERROR_DUPLICATE_RECORD_TYPE_FIELDS: repeated field " + field.stellaident_);
      }
      fields.emplace(field.stellaident_, readType(*field.type_, program, names));
    }
    return Type::record(std::move(fields));
  }
  if (const auto* tuple = dynamic_cast<const TypeTuple*>(&syntax)) {
    if (tuple->listtype_->empty() && emptyBracesAreRecord(program)) return Type::record({});
    requireTuple(program, tuple->listtype_->size());
    Type::Tuple elements;
    for (const auto* element : *tuple->listtype_) elements.push_back(readType(*element, program, names));
    return Type::tuple(std::move(elements));
  }
  if (dynamic_cast<const TypeUnit*>(&syntax)) {
    requireExtension(program, "Unit", "#unit-type");
    return Type::unit();
  }
  if (dynamic_cast<const TypeNat*>(&syntax)) return Type::nat();
  if (dynamic_cast<const TypeBool*>(&syntax)) return Type::boolean();
  if (const auto* arrow = dynamic_cast<const TypeFun*>(&syntax)) {
    requireArity(program, arrow->listtype_->size());
    std::vector<Type> parameters;
    for (const auto* type : *arrow->listtype_) parameters.push_back(readType(*type, program, names));
    return Type::function(std::move(parameters), readType(*arrow->type_, program, names));
  }
  throw std::runtime_error("unsupported type annotation");
}

namespace {

struct Scope {
  const ProgramInfo& program;
  const Scope* parent;
  std::map<std::string, Type> bindings;
  TypeNames typeNames = parent ? parent->typeNames : TypeNames{};

  Type lookup(const std::string& identifier) const {
    for (auto* scope = this; scope; scope = scope->parent) {
      const auto it = scope->bindings.find(identifier);
      if (it != scope->bindings.end()) return it->second;
    }
    throw std::runtime_error("ERROR_UNDEFINED_VARIABLE: unknown variable " + identifier);
  }
};

bool compatible(const Type& actual, const Type& expected, const ProgramInfo& program) {
  return program.extensions.count("#structural-subtyping") ? actual.isSubtypeOf(expected) : actual == expected;
}

std::vector<Type> bindParameters(const ListParamDecl& declarations, Scope& scope,
                                 const Type::Function* expected = nullptr) {
  requireArity(scope.program, declarations.size());
  std::vector<Type> parameters;
  for (const auto* entry : declarations) {
    const auto& parameter = static_cast<const AParamDecl&>(*entry);
    const Type type = readType(*parameter.type_, scope.program, scope.typeNames);
    if (expected && !compatible(expected->parameters[parameters.size()], type, scope.program)) {
      throw std::runtime_error("ERROR_UNEXPECTED_TYPE_FOR_PARAMETER: expected " +
                               expected->parameters[parameters.size()].diagnosticString() + ", got " + type.diagnosticString());
    }
    scope.bindings.insert_or_assign(parameter.stellaident_, type);
    parameters.push_back(type);
  }
  return parameters;
}

Type typeOf(const Expr& expr, const Scope& scope, const Type* expected = nullptr);

Type mergeBranch(const Type& previous, const Expr& branch, const Scope& scope, const Type* expected) {
  if (scope.program.inference) {
    typeOf(branch, scope, &previous);
    return previous;
  }
  if (expected || !scope.program.extensions.count("#structural-subtyping")) {
    return typeOf(branch, scope, expected ? expected : &previous);
  }
  try {
    const Type next = typeOf(branch, scope);
    const auto bound = previous.commonBound(next, true, scope.program.extensions.count("#top-type"),
                                           scope.program.extensions.count("#bottom-type"));
    if (bound) return *bound;
    throw std::runtime_error("ERROR_UNEXPECTED_SUBTYPE: no common type for " +
                             previous.diagnosticString() + " and " + next.diagnosticString());
  } catch (const NeedsContext&) {
    return typeOf(branch, scope, &previous);
  }
}

Type recordType(const ListBinding& bindings, const Scope& scope, const Type* expected) {
  requireExtension(scope.program, "record", "#records");
  const auto* required = expected ? expected->asRecord() : nullptr;
  if (expected && !required) {
    throw std::runtime_error("ERROR_UNEXPECTED_RECORD: expected " + expected->diagnosticString());
  }

  std::set<std::string> labels;
  for (const auto* entry : bindings) {
    const auto& field = static_cast<const ABinding&>(*entry);
    if (!labels.insert(field.stellaident_).second) {
      throw std::runtime_error("ERROR_DUPLICATE_RECORD_FIELDS: repeated field " + field.stellaident_);
    }
  }
  if (required) {
    for (const auto& field : *required) {
      if (!labels.count(field.first)) {
        throw std::runtime_error("ERROR_MISSING_RECORD_FIELDS: missing field " + field.first);
      }
    }
    for (const auto& label : labels) {
      if (!required->count(label) && !scope.program.extensions.count("#structural-subtyping")) {
        throw std::runtime_error("ERROR_UNEXPECTED_RECORD_FIELDS: unexpected field " + label);
      }
    }
  }

  Type::Record fields;
  for (const auto* entry : bindings) {
    const auto& field = static_cast<const ABinding&>(*entry);
    const auto& name = field.stellaident_;
    const Type* context = required && required->count(name) ? &required->at(name) : nullptr;
    fields.emplace(name, typeOf(*field.expr_, scope, context));
  }
  return Type::record(std::move(fields));
}

Type tupleType(const Tuple& tuple, const Scope& scope, const Type* expected) {
  const size_t size = tuple.listexpr_->size();
  if (size == 0 && (emptyBracesAreRecord(scope.program) || (expected && expected->asRecord()))) {
    return recordType(ListBinding{}, scope, expected);
  }
  requireTuple(scope.program, size);
  const auto* fields = expected ? expected->asTuple() : nullptr;
  if (expected && !fields) {
    throw std::runtime_error("ERROR_UNEXPECTED_TUPLE: expected " + expected->diagnosticString());
  }
  if (fields && size != fields->size()) {
    throw std::runtime_error("ERROR_UNEXPECTED_TUPLE_LENGTH: expected " + std::to_string(fields->size()) +
                             " elements, got " + std::to_string(size));
  }
  Type::Tuple elements;
  for (size_t i = 0; i < size; ++i) {
    elements.push_back(typeOf(*(*tuple.listexpr_)[i], scope, fields ? &(*fields)[i] : nullptr));
  }
  return Type::tuple(std::move(elements));
}

Type variantType(const Variant& value, const Scope& scope, const Type* expected) {
  const bool exceptionVariant = expected && scope.program.exceptionType && *expected == *scope.program.exceptionType &&
                                scope.program.extensions.count("#open-variant-exceptions") && expected->asVariant();
  if (!exceptionVariant) requireExtension(scope.program, "variant", "#variants");
  if (!expected) {
    if (scope.program.extensions.count("#ambiguous-type-as-bottom")) {
      const auto* data = dynamic_cast<const SomeExprData*>(value.exprdata_);
      std::optional<Type> payload;
      if (data) payload = typeOf(*data->expr_, scope);
      else requireExtension(scope.program, "nullary label", "#nullary-variant-labels");
      return Type::variant({{value.stellaident_, payload}});
    }
    throw NeedsContext("ERROR_AMBIGUOUS_VARIANT_TYPE: cannot infer a variant type for label " +
                             value.stellaident_);
  }
  const auto* alternatives = expected->asVariant();
  if (!alternatives) {
    throw std::runtime_error("ERROR_UNEXPECTED_VARIANT: expected " + expected->diagnosticString() +
                             ", got variant label " + value.stellaident_);
  }
  const auto tag = alternatives->find(value.stellaident_);
  if (tag == alternatives->end()) {
    throw std::runtime_error("ERROR_UNEXPECTED_VARIANT_LABEL: unknown label " + value.stellaident_);
  }
  const auto* payload = dynamic_cast<const SomeExprData*>(value.exprdata_);
  if (tag->second) {
    if (!payload) throw std::runtime_error("ERROR_MISSING_DATA_FOR_LABEL: missing data for " + value.stellaident_);
    typeOf(*payload->expr_, scope, &*tag->second);
  } else if (payload) {
    throw std::runtime_error("ERROR_UNEXPECTED_DATA_FOR_NULLARY_LABEL: unexpected data for " + value.stellaident_);
  }
  return *expected;
}

Type injectionType(const Expr& payload, bool left, const Scope& scope, const Type* expected) {
  requireExtension(scope.program, "injection", "#sum-types");
  if (!expected) {
    const auto& inference = scope.program.inference;
    if (!inference && !scope.program.extensions.count("#ambiguous-type-as-bottom")) {
      throw NeedsContext("ERROR_AMBIGUOUS_SUM_TYPE: injection needs a sum type");
    }
    const Type known = typeOf(payload, scope);
    const Type unknown = inference ? inference->fresh() : Type::bottom();
    return left ? Type::sum(known, unknown) : Type::sum(unknown, known);
  }
  const auto* sum = expected->asSum();
  if (!sum) throw std::runtime_error("ERROR_UNEXPECTED_INJECTION: expected " + expected->diagnosticString());
  typeOf(payload, scope, left ? &sum->left : &sum->right);
  return *expected;
}

Type matchType(const Match& match, const Scope& scope, const Type* expected) {
  const bool structural = scope.program.extensions.count("#structural-patterns");
  if (!structural && !scope.program.extensions.count("#type-cast-patterns") && !scope.program.extensions.count("#sum-types") && !scope.program.extensions.count("#variants")) {
    throw std::runtime_error("match requires #sum-types, #variants, #structural-patterns or #type-cast-patterns");
  }
  if (match.listmatchcase_->empty()) {
    throw std::runtime_error("ERROR_ILLEGAL_EMPTY_MATCHING: match needs at least one branch");
  }
  const Type subject = typeOf(*match.expr_, scope);
  std::optional<Type> inferredSum;
  std::vector<CheckedPattern> patterns;
  std::optional<Type> result;
  for (const auto* entry : *match.listmatchcase_) {
    const auto& branch = static_cast<const AMatchCase&>(*entry);
    Scope local{scope.program, &scope, {}};
    const Type* patternType = &subject;
    if (scope.program.inference && !subject.asSum() &&
        (dynamic_cast<const PatternInl*>(branch.pattern_) || dynamic_cast<const PatternInr*>(branch.pattern_))) {
      if (!inferredSum) {
        requireExtension(scope.program, "sum pattern", "#sum-types");
        const Type left = scope.program.inference->fresh();
        inferredSum = Type::sum(left, scope.program.inference->fresh());
        scope.program.inference->constrain(subject, *inferredSum, *match.expr_);
      }
      patternType = &*inferredSum;
    }
    auto pattern = checkPattern(*branch.pattern_, *patternType, local.bindings, scope.program, scope.typeNames);
    if (!scope.program.inference) patterns.push_back(std::move(pattern));
    result = result ? mergeBranch(*result, *branch.expr_, local, expected)
                    : typeOf(*branch.expr_, local, expected);
  }
  if (!scope.program.inference && !exhaustive(patterns, subject, scope.program.extensions.count("#structural-subtyping"))) {
    throw std::runtime_error("ERROR_NONEXHAUSTIVE_MATCH_PATTERNS: some values of " + subject.diagnosticString() + " are uncovered");
  }
  return *result;
}

const Type* expectedListElement(const Scope& scope, const Type* expected) {
  requireExtension(scope.program, "list", "#lists");
  if (!expected) return nullptr;
  const auto* element = expected->listElement();
  if (!element) throw std::runtime_error("ERROR_UNEXPECTED_LIST: expected " + expected->diagnosticString());
  return element;
}

Type listLiteralType(const ListExpr& elements, const Scope& scope, const Type* expected) {
  const Type* context = expectedListElement(scope, expected);
  if (elements.empty()) {
    if (scope.program.inference) return Type::list(scope.program.inference->fresh());
    if (!context && scope.program.extensions.count("#ambiguous-type-as-bottom")) return Type::list(Type::bottom());
    if (!context) throw NeedsContext("ERROR_AMBIGUOUS_LIST: empty list needs an element type");
    return *expected;
  }
  auto it = elements.begin();
  Type element = typeOf(**it, scope, context);
  for (++it; it != elements.end(); ++it) element = mergeBranch(element, **it, scope, context);
  return Type::list(element);
}

bool bottomOperand(const Type& type, const Scope& scope) {
  return scope.program.extensions.count("#structural-subtyping") && type == Type::bottom();
}

Type listOperandType(const Expr& operand, const Scope& scope, const char* operation) {
  requireExtension(scope.program, operation, "#lists");
  const Type list = typeOf(operand, scope);
  if (auto& inference = scope.program.inference) {
    const Type shape = Type::list(inference->fresh());
    inference->constrain(list, shape, operand);
    return shape;
  }
  if (bottomOperand(list, scope)) return Type::list(Type::bottom());
  if (!list.listElement()) {
    throw std::runtime_error(std::string("ERROR_NOT_A_LIST: ") + operation +
                             " requires a list, got " + list.diagnosticString());
  }
  return list;
}

Type letrecType(const LetRec& letrec, const Scope& outer, const Type* expected) {
  requireExtension(outer.program, "letrec", "#letrec-bindings");
  requireExtension(outer.program, "recursive binding annotation", "#pattern-ascriptions");
  Scope local{outer.program, &outer, {}};
  std::vector<std::pair<const Expr*, Type>> definitions;
  // All names in the group are visible in every definition and in the body.
  for (const auto* entry : *letrec.listpatternbinding_) {
    const auto& binding = static_cast<const APatternBinding&>(*entry);
    const auto* annotation = dynamic_cast<const PatternAsc*>(binding.pattern_);
    const auto* variable = annotation ? dynamic_cast<const PatternVar*>(annotation->pattern_) : nullptr;
    if (!variable) throw std::runtime_error("letrec requires a variable with a type annotation");
    const Type declared = readType(*annotation->type_, outer.program, outer.typeNames);
    if (!local.bindings.emplace(variable->stellaident_, declared).second) {
      throw std::runtime_error("duplicate recursive binding " + variable->stellaident_);
    }
    definitions.emplace_back(binding.expr_, declared);
  }
  for (const auto& [expression, declared] : definitions) typeOf(*expression, local, &declared);
  return typeOf(*letrec.expr_, local, expected);
}

const Type& exceptionType(const ProgramInfo& program) {
  requireExtension(program, "exception handling", "#exceptions");
  if (!program.exceptionType) {
    throw std::runtime_error("ERROR_EXCEPTION_TYPE_NOT_DECLARED: declare the exception type");
  }
  return *program.exceptionType;
}

Type referenceOperand(const Expr& expr, const Scope& scope, const Type& bottomElement) {
  const Type operand = typeOf(expr, scope);
  if (bottomOperand(operand, scope)) return bottomElement;
  if (!operand.referent()) {
    throw std::runtime_error("ERROR_NOT_A_REFERENCE: expected a reference, got " + operand.diagnosticString());
  }
  return *operand.referent();
}

Type infer(const Expr& expr, const Scope& scope, const Type* expected) {
  if (const auto* seq = dynamic_cast<const Sequence*>(&expr)) {
    requireExtension(scope.program, "sequence", "#sequencing");
    const Type unit = Type::unit();
    typeOf(*seq->expr_1, scope, &unit);
    return typeOf(*seq->expr_2, scope, expected);
  }
  if (const auto* ref = dynamic_cast<const Ref*>(&expr)) {
    requireExtension(scope.program, "new", "#references");
    const auto* element = expected ? expected->referent() : nullptr;
    const Type actual = typeOf(*ref->expr_, scope, element);
    return Type::reference(element ? *element : actual);
  }
  if (const auto* deref = dynamic_cast<const Deref*>(&expr)) {
    requireExtension(scope.program, "dereference", "#references");
    return referenceOperand(*deref->expr_, scope, Type::bottom());
  }
  if (const auto* assign = dynamic_cast<const Assign*>(&expr)) {
    requireExtension(scope.program, "assignment", "#references");
    const Type element = referenceOperand(*assign->expr_1, scope, Type::top());
    typeOf(*assign->expr_2, scope, &element);
    return Type::unit();
  }
  if (dynamic_cast<const ConstMemory*>(&expr)) {
    requireExtension(scope.program, "memory address", "#references");
    const bool unconstrained = !expected || (*expected == Type::top() && scope.program.extensions.count("#structural-subtyping"));
    if (unconstrained && scope.program.extensions.count("#ambiguous-type-as-bottom")) {
      return Type::reference(Type::bottom());
    }
    if (!expected) throw NeedsContext("ERROR_AMBIGUOUS_REFERENCE_TYPE: address needs a reference type");
    if (!expected->referent()) {
      throw std::runtime_error("ERROR_UNEXPECTED_MEMORY_ADDRESS: expected " + expected->diagnosticString());
    }
    return *expected;
  }
  if (dynamic_cast<const Panic*>(&expr)) {
    requireExtension(scope.program, "panic!", "#panic");
    if (!expected && scope.program.extensions.count("#ambiguous-type-as-bottom")) return Type::bottom();
    if (!expected) throw NeedsContext("ERROR_AMBIGUOUS_PANIC_TYPE: panic! needs a result type");
    return *expected;
  }
  if (const auto* raised = dynamic_cast<const Throw*>(&expr)) {
    const Type& payload = exceptionType(scope.program);
    typeOf(*raised->expr_, scope, &payload);
    if (!expected && scope.program.extensions.count("#ambiguous-type-as-bottom")) return Type::bottom();
    if (!expected) throw NeedsContext("ERROR_AMBIGUOUS_THROW_TYPE: throw needs a result type");
    return *expected;
  }
  if (const auto* attempt = dynamic_cast<const TryWith*>(&expr)) {
    exceptionType(scope.program);
    const Type result = typeOf(*attempt->expr_1, scope, expected);
    return mergeBranch(result, *attempt->expr_2, scope, expected);
  }
  if (const auto* attempt = dynamic_cast<const TryCatch*>(&expr)) {
    const Type& payload = exceptionType(scope.program);
    const Type result = typeOf(*attempt->expr_1, scope, expected);
    Scope handler{scope.program, &scope, {}};
    checkPattern(*attempt->pattern_, payload, handler.bindings, scope.program, scope.typeNames);
    return mergeBranch(result, *attempt->expr_2, handler, expected);
  }
  if (const auto* cast = dynamic_cast<const TypeCast*>(&expr)) {
    requireExtension(scope.program, "cast as", "#type-cast");
    typeOf(*cast->expr_, scope);
    return readType(*cast->type_, scope.program, scope.typeNames);
  }
  if (const auto* attempt = dynamic_cast<const TryCastAs*>(&expr)) {
    requireExtension(scope.program, "try cast as", "#try-cast-as");
    typeOf(*attempt->expr_1, scope);
    const Type target = readType(*attempt->type_, scope.program, scope.typeNames);
    Scope success{scope.program, &scope, {}};
    checkPattern(*attempt->pattern_, target, success.bindings, scope.program, scope.typeNames);
    const Type result = typeOf(*attempt->expr_2, success, expected);
    return mergeBranch(result, *attempt->expr_3, scope, expected);
  }
  if (const auto* abstraction = dynamic_cast<const TypeAbstraction*>(&expr)) {
    requireExtension(scope.program, "generic abstraction", "#universal-types");
    Scope body{scope.program, &scope, {}};
    auto parameters = bindTypeNames(*abstraction->liststellaident_, body.typeNames);
    std::optional<Type> context;
    if (const auto* q = expected ? expected->asUniversal() : nullptr) {
      if (parameters.size() != q->parameters.size()) {
        throw std::runtime_error("ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION: generic abstraction has incorrect binder arity");
      }
      context = q->instantiate(parameters);
    }
    const Type result = typeOf(*abstraction->expr_, body, context ? &*context : nullptr);
    return Type::universal(std::move(parameters), result);
  }
  if (const auto* application = dynamic_cast<const TypeApplication*>(&expr)) {
    requireExtension(scope.program, "type application", "#universal-types");
    const Type callee = typeOf(*application->expr_, scope);
    const auto* generic = callee.asUniversal();
    if (!generic) {
      throw std::runtime_error("ERROR_NOT_A_GENERIC_FUNCTION: cannot specialize " + callee.diagnosticString());
    }
    if (generic->parameters.size() != application->listtype_->size()) {
      throw std::runtime_error("ERROR_INCORRECT_NUMBER_OF_TYPE_ARGUMENTS: expected " +
                               std::to_string(generic->parameters.size()) + ", got " +
                               std::to_string(application->listtype_->size()));
    }
    std::vector<Type> arguments;
    for (const auto* arg : *application->listtype_) arguments.push_back(readType(*arg, scope.program, scope.typeNames));
    return generic->instantiate(arguments);
  }
  if (const auto* letrec = dynamic_cast<const LetRec*>(&expr)) return letrecType(*letrec, scope, expected);
  if (const auto* head = dynamic_cast<const Head*>(&expr)) {
    const Type list = listOperandType(*head->expr_, scope, "List::head");
    return *list.listElement();
  }
  if (const auto* tail = dynamic_cast<const Tail*>(&expr)) {
    return listOperandType(*tail->expr_, scope, "List::tail");
  }
  if (const auto* empty = dynamic_cast<const IsEmpty*>(&expr)) {
    listOperandType(*empty->expr_, scope, "List::isempty");
    return Type::boolean();
  }
  // Top accepts an introduction form without supplying types for its components.
  const Type* componentContext = expected;
  if (expected && *expected == Type::top() && scope.program.extensions.count("#structural-subtyping")) {
    componentContext = nullptr;
  }
  if (const auto* cons = dynamic_cast<const ConsList*>(&expr)) {
    const Type* context = expectedListElement(scope, componentContext);
    const Type head = typeOf(*cons->expr_1, scope, context);
    const Type list = Type::list(head);
    const Type result = mergeBranch(list, *cons->expr_2, scope, componentContext);
    if (!result.listElement()) throw std::runtime_error("ERROR_UNEXPECTED_SUBTYPE: cons tail must be a list");
    return result;
  }
  if (const auto* list = dynamic_cast<const List*>(&expr)) return listLiteralType(*list->listexpr_, scope, componentContext);
  if (const auto* match = dynamic_cast<const Match*>(&expr)) return matchType(*match, scope, expected);
  if (const auto* variant = dynamic_cast<const Variant*>(&expr)) return variantType(*variant, scope, componentContext);
  if (const auto* left = dynamic_cast<const Inl*>(&expr)) return injectionType(*left->expr_, true, scope, componentContext);
  if (const auto* right = dynamic_cast<const Inr*>(&expr)) return injectionType(*right->expr_, false, scope, componentContext);
  if (const auto* record = dynamic_cast<const Record*>(&expr)) {
    return recordType(*record->listbinding_, scope, componentContext);
  }
  if (const auto* projection = dynamic_cast<const DotRecord*>(&expr)) {
    requireExtension(scope.program, "field access", "#records");
    const Type operand = typeOf(*projection->expr_, scope);
    if (bottomOperand(operand, scope)) return Type::bottom();
    if (scope.program.inference && operand.inferenceId()) {
      return scope.program.inference->project(operand, projection->stellaident_, expr);
    }
    return operand.recordField(projection->stellaident_);
  }
  if (const auto* projection = dynamic_cast<const DotTuple*>(&expr)) {
    if (!scope.program.extensions.count("#pairs")) {
      requireExtension(scope.program, "tuple projection", "#tuples");
    }
    const Type operand = typeOf(*projection->expr_, scope);
    if (bottomOperand(operand, scope)) {
      const int index = projection->integer_;
      if (index <= 0 || (index > 2 && !scope.program.extensions.count("#tuples"))) {
        throw std::runtime_error("ERROR_TUPLE_INDEX_OUT_OF_BOUNDS: invalid projection");
      }
      return Type::bottom();
    }
    if (auto& inference = scope.program.inference; inference && !operand.asTuple()) {
      const int index = projection->integer_;
      if (index != 1 && index != 2) throw std::runtime_error("ERROR_TUPLE_INDEX_OUT_OF_BOUNDS: expected pair index 1 or 2");
      Type::Tuple pair{inference->fresh(), inference->fresh()};
      inference->constrain(operand, Type::tuple(pair), *projection->expr_);
      return pair[index - 1];
    }
    const auto* elements = operand.asTuple();
    if (!elements) {
      throw std::runtime_error("ERROR_NOT_A_TUPLE: cannot project from " + operand.diagnosticString());
    }
    const auto index = projection->integer_;
    if (index < 0) {
      throw std::runtime_error("ERROR_TUPLE_INDEX_OUT_OF_BOUNDS: index exceeds the integer range");
    }
    if (index == 0 || static_cast<size_t>(index) > elements->size()) {
      throw std::runtime_error("ERROR_TUPLE_INDEX_OUT_OF_BOUNDS: no component " + std::to_string(index));
    }
    return (*elements)[static_cast<size_t>(index) - 1];
  }
  if (const auto* tuple = dynamic_cast<const Tuple*>(&expr)) return tupleType(*tuple, scope, componentContext);
  if (const auto* ascription = dynamic_cast<const TypeAsc*>(&expr)) {
    requireExtension(scope.program, "as", "#type-ascriptions");
    const Type declared = readType(*ascription->type_, scope.program, scope.typeNames);
    typeOf(*ascription->expr_, scope, &declared);
    return declared;
  }
  if (const auto* let = dynamic_cast<const Let*>(&expr)) {
    requireExtension(scope.program, "let", "#let-bindings");
    if (let->listpatternbinding_->size() != 1) {
      throw std::runtime_error("simple let requires one binding");
    }
    const auto& binding = static_cast<const APatternBinding&>(*let->listpatternbinding_->front());
    const bool structural = scope.program.extensions.count("#structural-patterns");
    if (!structural && !dynamic_cast<const PatternVar*>(binding.pattern_) && !dynamic_cast<const PatternCastAs*>(binding.pattern_)) {
      throw std::runtime_error("simple let requires a variable pattern");
    }
    const Type bound = typeOf(*binding.expr_, scope);
    Scope body{scope.program, &scope, {}};
    checkPattern(*binding.pattern_, bound, body.bindings, scope.program, scope.typeNames);
    return typeOf(*let->expr_, body, expected);
  }
  if (const auto* fix = dynamic_cast<const Fix*>(&expr)) {
    requireExtension(scope.program, "fix", "#fixpoint-combinator");
    const Type operand = typeOf(*fix->expr_, scope);
    if (auto& inference = scope.program.inference) {
      const Type result = inference->fresh();
      inference->constrain(operand, Type::function(result, result), *fix->expr_);
      return result;
    }
    if (bottomOperand(operand, scope)) return Type::bottom();
    const auto* arrow = operand.asFunction();
    if (!arrow) {
      throw std::runtime_error("ERROR_NOT_A_FUNCTION: fix requires a function, got " + operand.diagnosticString());
    }
    if (arrow->parameters.size() != 1 || !compatible(arrow->result, arrow->parameters.front(), scope.program)) {
      if (scope.program.extensions.count("#structural-subtyping")) {
        throw std::runtime_error("ERROR_UNEXPECTED_SUBTYPE: fix requires a unary function whose result fits its parameter");
      }
      throw std::runtime_error("ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION: fix requires equal parameter "
                               "and result types, got " + operand.diagnosticString());
    }
    return arrow->result;
  }
  if (const auto* call = dynamic_cast<const Application*>(&expr)) {
    const Type callee = typeOf(*call->expr_, scope);
    if (auto& inference = scope.program.inference) {
      requireArity(scope.program, call->listexpr_->size());
      std::vector<Type> parameters;
      for (size_t i = 0; i < call->listexpr_->size(); ++i) parameters.push_back(inference->fresh());
      const Type result = inference->fresh();
      inference->constrain(callee, Type::function(parameters, result), *call->expr_);
      for (size_t i = 0; i < parameters.size(); ++i) typeOf(*(*call->listexpr_)[i], scope, &parameters[i]);
      return result;
    }
    if (bottomOperand(callee, scope)) {
      requireArity(scope.program, call->listexpr_->size());
      const Type top = Type::top();
      for (const auto* arg : *call->listexpr_) typeOf(*arg, scope, &top);
      return Type::bottom();
    }
    const auto* arrow = callee.asFunction();
    if (!arrow) {
      throw std::runtime_error("ERROR_NOT_A_FUNCTION: cannot call a value of type " + callee.diagnosticString());
    }
    if (call->listexpr_->size() != arrow->parameters.size()) {
      throw std::runtime_error("ERROR_INCORRECT_NUMBER_OF_ARGUMENTS: expected " +
                               std::to_string(arrow->parameters.size()) + ", got " +
                               std::to_string(call->listexpr_->size()));
    }
    for (size_t i = 0; i < arrow->parameters.size(); ++i) {
      typeOf(*(*call->listexpr_)[i], scope, &arrow->parameters[i]);
    }
    return arrow->result;
  }
  if (const auto* lambda = dynamic_cast<const Abstraction*>(&expr)) {
    const auto* arrow = componentContext ? componentContext->asFunction() : nullptr;
    if (componentContext && !arrow) {
      throw std::runtime_error("ERROR_UNEXPECTED_LAMBDA: expected " + componentContext->diagnosticString());
    }
    if (arrow && arrow->parameters.size() != lambda->listparamdecl_->size()) {
      throw std::runtime_error("ERROR_UNEXPECTED_NUMBER_OF_PARAMETERS_IN_LAMBDA: expected " +
                               std::to_string(arrow->parameters.size()) + ", got " +
                               std::to_string(lambda->listparamdecl_->size()));
    }
    Scope body{scope.program, &scope, {}};
    auto parameters = bindParameters(*lambda->listparamdecl_, body, arrow);
    const Type result = typeOf(*lambda->expr_, body, arrow ? &arrow->result : nullptr);
    return Type::function(std::move(parameters), result);
  }
  if (const auto* condition = dynamic_cast<const If*>(&expr)) {
    const Type boolean = Type::boolean();
    typeOf(*condition->expr_1, scope, &boolean);
    const Type branch = typeOf(*condition->expr_2, scope, expected);
    return mergeBranch(branch, *condition->expr_3, scope, expected);
  }
  const Type nat = Type::nat();
  if (const auto* rec = dynamic_cast<const NatRec*>(&expr)) {
    typeOf(*rec->expr_1, scope, &nat);
    const Type accumulator = typeOf(*rec->expr_2, scope, expected);
    const Type step = Type::function(nat, Type::function(accumulator, accumulator));
    typeOf(*rec->expr_3, scope, &step);
    return accumulator;
  }
  if (const auto* successor = dynamic_cast<const Succ*>(&expr)) {
    typeOf(*successor->expr_, scope, &nat);
    return nat;
  }
  if (const auto* predecessor = dynamic_cast<const Pred*>(&expr)) {
    typeOf(*predecessor->expr_, scope, &nat);
    return nat;
  }
  if (const auto* isZero = dynamic_cast<const IsZero*>(&expr)) {
    typeOf(*isZero->expr_, scope, &nat);
    return Type::boolean();
  }
  if (const auto* variable = dynamic_cast<const Var*>(&expr)) {
    return scope.lookup(variable->stellaident_);
  }
  if (dynamic_cast<const ConstUnit*>(&expr)) {
    requireExtension(scope.program, "unit", "#unit-type");
    return Type::unit();
  }
  if (dynamic_cast<const ConstTrue*>(&expr) || dynamic_cast<const ConstFalse*>(&expr)) {
    return Type::boolean();
  }
  if (const auto* number = dynamic_cast<const ConstInt*>(&expr)) {
    if (number->integer_ != 0) requireExtension(scope.program, "positive literal", "#natural-literals");
    return Type::nat();
  }
  throw std::runtime_error("unsupported expression in the core typechecker");
}

Type typeOf(const Expr& expr, const Scope& scope, const Type* expected) {
  if (auto& inference = scope.program.inference) {
    const Type actual = infer(expr, scope, nullptr);
    if (expected) inference->constrain(actual, *expected, expr);
    return actual;
  }
  const bool subtyping = scope.program.extensions.count("#structural-subtyping");
  const Type actual = infer(expr, scope, expected);
  if (expected && subtyping) {
    if (!actual.isSubtypeOf(*expected)) {
      throw std::runtime_error("ERROR_UNEXPECTED_SUBTYPE: expected a subtype of " +
                               expected->diagnosticString() + ", got " + actual.diagnosticString());
    }
    return *expected;
  }
  if (expected && !(actual == *expected)) {
    throw std::runtime_error("ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION: expected " +
                             expected->diagnosticString() + ", got " + actual.diagnosticString());
  }
  return actual;
}

void checkDeclaration(const Decl& declaration, Scope& enclosing);

template<class Function>
void checkFunction(const Function& function, Scope& enclosing, const ListStellaIdent* typeNames) {
  const auto& info = enclosing.program;
  if (!enclosing.parent && function.stellaident_ == "main" && function.listparamdecl_->size() != 1) {
    throw std::runtime_error("ERROR_INCORRECT_ARITY_OF_MAIN: main must take one parameter");
  }
  const auto* returns = dynamic_cast<const SomeReturnType*>(function.returntype_);
  if (!returns) throw std::runtime_error("core functions require a return type");
  Scope scope{info, &enclosing, {}};
  std::vector<Type> typeParameters;
  if (typeNames) typeParameters = bindTypeNames(*typeNames, scope.typeNames);
  auto parameters = bindParameters(*function.listparamdecl_, scope);
  const Type resultType = readType(*returns->type_, info, scope.typeNames);
  Type signature = Type::function(std::move(parameters), resultType);
  if (typeNames) signature = Type::universal(std::move(typeParameters), signature);
  enclosing.bindings.insert_or_assign(function.stellaident_, signature);
  if (!function.listdecl_->empty()) {
    requireExtension(info, "nested function", "#nested-function-declarations");
    for (const auto* nested : *function.listdecl_) checkDeclaration(*nested, scope);
  }
  typeOf(*function.expr_, scope, &resultType);
}

void checkDeclaration(const Decl& declaration, Scope& enclosing) {
  if (const auto* ordinary = dynamic_cast<const DeclFun*>(&declaration)) {
    checkFunction(*ordinary, enclosing, nullptr);
  } else if (const auto* generic = dynamic_cast<const DeclFunGeneric*>(&declaration)) {
    requireExtension(enclosing.program, "generic function", "#universal-types");
    checkFunction(*generic, enclosing, generic->liststellaident_);
  } else {
    throw std::runtime_error("unsupported declaration");
  }
}

} // namespace

ProgramInfo checkProgram(const AProgram& program) {
  ProgramInfo info;
  for (const auto* extension : *program.listextension_) {
    const auto& names = *static_cast<const AnExtension&>(*extension).listextensionname_;
    info.extensions.insert(names.begin(), names.end());
  }

  if (info.extensions.count("#type-reconstruction")) info.inference = std::make_shared<Inference>();
  Scope global{info, nullptr, {}};
  // Exception declarations are global. Diagnose a malformed declaration at
  // its source position, after any errors in functions preceding it.
  Type::Alternatives openTags;
  const Decl* invalidDeclaration = nullptr;
  std::exception_ptr declarationError;
  for (const auto* declaration : *program.listdecl_) {
    const auto* exception = dynamic_cast<const DeclExceptionType*>(declaration);
    const auto* tag = dynamic_cast<const DeclExceptionVariant*>(declaration);
    if (!exception && !tag) continue;
    try {
      requireExtension(info, "exception declaration", "#exceptions");
      if (tag) {
        requireExtension(info, "exception variant declaration", "#open-variant-exceptions");
        if (info.exceptionType) throw std::runtime_error("cannot mix open and closed exception declarations");
        if (openTags.count(tag->stellaident_)) {
          throw std::runtime_error("ERROR_DUPLICATE_VARIANT_TYPE_FIELDS: repeated exception label " + tag->stellaident_);
        }
        openTags.emplace(tag->stellaident_, readType(*tag->type_, info));
        continue;
      }
      if (!openTags.empty()) throw std::runtime_error("cannot mix open and closed exception declarations");
      if (!info.extensions.count("#exception-type-annotation")) {
        requireExtension(info, "exception declaration", "#exception-type-declaration");
      }
      if (info.exceptionType) throw std::runtime_error("duplicate exception type declaration");
      info.exceptionType = readType(*exception->type_, info);
    } catch (const std::runtime_error&) {
      invalidDeclaration = declaration;
      declarationError = std::current_exception();
      break;
    }
  }
  if (!openTags.empty()) info.exceptionType = Type::variant(std::move(openTags));
  try {
    for (const auto* declaration : *program.listdecl_) {
      if (declaration == invalidDeclaration) std::rethrow_exception(declarationError);
      if (!dynamic_cast<const DeclExceptionType*>(declaration) && !dynamic_cast<const DeclExceptionVariant*>(declaration)) {
        checkDeclaration(*declaration, global);
      }
    }
  } catch (const std::runtime_error&) {
    // A collection error must not mask an earlier inconsistent constraint.
    if (info.inference) info.inference->solve();
    throw;
  }
  if (info.inference) {
    const auto solution = info.inference->solve();
    for (auto& entry : global.bindings) entry.second = solution.apply(entry.second);
    info.inference.reset();
  }
  info.functions = std::move(global.bindings);
  if (info.functions.count("main") == 0) {
    throw std::runtime_error("ERROR_MISSING_MAIN: program must declare a main function");
  }
  return info;
}

} // namespace stella
