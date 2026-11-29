#pragma once

#include "Absyn.H"
#include "type.hpp"

#include <optional>

namespace stella {

struct ProgramInfo;

// An empty tag is a variable. For a constructor, alternatives is the number
// of distinct constructors of its subject type.
struct CheckedPattern {
  std::string tag;
  size_t alternatives = 0;
  std::vector<CheckedPattern> children;
  // Positive integer literals expose a predecessor only when a column is specialized.
  std::optional<int> positiveLiteral = std::nullopt;
  enum class Form { Constructor, Choice, EveryElement };
  Form form = Form::Constructor;
  // Keep dynamic tests until coverage knows the type of the original subject.
  std::optional<Type> castTarget = std::nullopt;
};

CheckedPattern checkPattern(const Pattern& pattern, const Type& subject,
                            std::map<std::string, Type>& bindings, const ProgramInfo& program, const TypeNames& names);
bool exhaustive(const std::vector<CheckedPattern>& branches, const Type& subject, bool subtyping);

}
