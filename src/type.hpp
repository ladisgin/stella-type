#pragma once

#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <variant>
#include <vector>

namespace stella {

class Type {
public:
  struct Universal;
  static Type universal(std::vector<Type> parameters, const Type& body);
  const Universal* asUniversal() const;
  struct Sum;
  static Type sum(const Type& left, const Type& right);
  const Sum* asSum() const;
  struct Function;
  using Tuple = std::vector<Type>;
  using Record = std::map<std::string, Type>;
  using Alternatives = std::map<std::string, std::optional<Type>>;
  static Type variant(Alternatives alternatives);
  const Alternatives* asVariant() const;
  const Record* asRecord() const;
  Type recordField(const std::string& name) const;
  const Tuple* asTuple() const;
  const Function* asFunction() const;

  static Type top();
  static Type bottom();
  std::optional<Type> commonBound(const Type& other, bool upper, bool allowTop, bool allowBottom) const;
  const void* nodeIdentity() const;
  bool anyChild(const std::function<bool(const Type&)>& predicate) const;
  Type mapChildren(const std::function<Type(const Type&)>& transform) const;
  bool isSubtypeOf(const Type& other) const;
  // Rigid variables have lexical identity independent of their printed name.
  static Type parameter(const std::string& name);
  const std::string* parameterId() const;
  static Type inferenceVariable(size_t id);
  const size_t* inferenceId() const;
  static Type nat();
  static Type boolean();
  static Type unit();
  static Type reference(const Type& element);
  const Type* referent() const;
  static Type list(const Type& element);
  const Type* listElement() const;
  static Type tuple(Tuple elements);
  static Type record(Record fields);
  static Type function(std::vector<Type> parameters, const Type& result);
  static Type function(const Type& parameter, const Type& result);

  Type(const Type&) = default;
  Type& operator=(const Type&) = default;
  bool operator==(const Type& other) const;
  std::string toString(size_t maxNodes) const;
  std::string diagnosticString() const;
  std::string toString() const;

private:
  enum class Primitive { Nat, Bool, Unit, Top, Bottom };
  using FunctionPtr = std::shared_ptr<const Function>;

  using TuplePtr = std::shared_ptr<const Tuple>;
  using RecordPtr = std::shared_ptr<const Record>;
  using VariantPtr = std::shared_ptr<const Alternatives>;
  using SumPtr = std::shared_ptr<const Sum>;
  struct Reference {
    std::shared_ptr<const Type> element;
    bool operator==(const Reference& other) const { return element == other.element; }
  };
  using ListPtr = std::shared_ptr<const Type>;
  using Value = std::variant<Primitive, FunctionPtr, TuplePtr, RecordPtr, SumPtr, VariantPtr, ListPtr, Reference, size_t, std::shared_ptr<const std::string>, std::shared_ptr<const Universal>>;
  std::string render(size_t& remaining) const;
  using ComparedNodes = std::map<const void*, std::set<const void*>>;
  bool equals(const Type& other, ComparedNodes& compared) const;
  explicit Type(Value value);
  Value value_;
};

using TypeNames = std::map<std::string, Type>;

struct Type::Sum {
  Type left;
  Type right;
};

struct Type::Universal {
  std::vector<Type> parameters;
  Type body;
  Type instantiate(const std::vector<Type>& arguments) const;
};

struct Type::Function {
  std::vector<Type> parameters;
  Type result;
};

}
