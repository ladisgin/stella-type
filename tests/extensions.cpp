#include "Parser.H"
#include "program.hpp"

#include <cstdio>
#include <iostream>
#include <memory>

static bool checkExtensions(const char* path, const std::set<std::string>& expected) {
  std::unique_ptr<FILE, decltype(&std::fclose)> input(std::fopen(path, "r"), std::fclose);
  if (!input) {
    return false;
  }
  std::unique_ptr<Program> ast(pProgram(input.get()));
  return ast && stella::checkProgram(static_cast<const AProgram&>(*ast)).extensions == expected;
}

int main() {
  if (!checkExtensions("tests/extensions.stella", {"#unit-type", "#pairs", "#let-bindings"}) ||
      !checkExtensions("examples/identity.stella", {})) {
    std::cerr << "unexpected extensions in program AST\n";
    return 1;
  }
}
