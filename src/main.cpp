#include "Parser.H"
#include "program.hpp"

#include <cstdio>
#include <exception>
#include <iostream>
#include <memory>

int main() {
  try {
    std::unique_ptr<Program> program(pProgram(stdin));
    if (!program) {
      return 1;
    }
    stella::checkProgram(static_cast<const AProgram&>(*program));
    return 0;
  } catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
