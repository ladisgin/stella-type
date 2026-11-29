#pragma once

#include "type.hpp"

class Expr;

namespace stella {

// The parsed program owns each source expression throughout constraint solving.
struct Constraint {
  Type actual;
  Type expected;
  const Expr& source;
  std::optional<std::string> field = std::nullopt;
};

class Substitution {
public:
  Type apply(const Type& type) const;
  void bind(size_t variable, const Type& type);

private:
  Type apply(const Type& type, std::map<const void*, Type>& cache) const;
  std::map<size_t, Type> images_;
};

class Inference {
public:
  void constrain(Type actual, Type expected, const Expr& source) {
    constraints_.push_back({std::move(actual), std::move(expected), source});
  }
  const std::vector<Constraint>& constraints() const { return constraints_; }

  Substitution solve() const;

  Type project(const Type& receiver, const std::string& field, const Expr& source) {
    Type result = fresh();
    constraints_.push_back({receiver, result, source, field});
    return result;
  }

  Type fresh() { return Type::inferenceVariable(++lastId_); }

  Type named(const std::string& name) {
    const auto it = names_.find(name);
    if (it != names_.end()) return it->second;
    return names_.emplace(name, fresh()).first->second;
  }

private:
  std::vector<Constraint> constraints_;
  size_t lastId_ = 0;
  std::map<std::string, Type> names_;
};

}
