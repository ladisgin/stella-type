#pragma once

#include "Absyn.H"

#include "inference.hpp"

#include <map>
#include <set>
#include <string>

namespace stella {

struct ProgramInfo {
  std::set<std::string> extensions;
  std::shared_ptr<Inference> inference;
  std::optional<Type> exceptionType;
  std::map<std::string, Type> functions;
};

Type readType(const ::Type& syntax, const ProgramInfo& program, const TypeNames& names = {});
ProgramInfo checkProgram(const AProgram& program);

}
