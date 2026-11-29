#include "Parser.H"
#include "program.hpp"

#include <stdexcept>

static void require(bool ok, const char* message) {
  if (!ok) throw std::runtime_error(message);
}

int main() {
  stella::ProgramInfo program;
  program.inference = std::make_shared<stella::Inference>();
  auto* params = new ListType;
  params->push_back(new TypeAuto);
  TypeFun syntax(params, new TypeAuto);
  const auto arrow = stella::readType(syntax, program);
  const auto& fn = *arrow.asFunction();
  require(fn.parameters.front().inferenceId() && fn.result.inferenceId() &&
          !(fn.parameters.front() == fn.result), "independent auto annotations");
  Var first("first");
  Var second("second");
  auto& inference = *program.inference;
  const auto x = inference.fresh();
  inference.constrain(x, stella::Type::nat(), first);
  inference.constrain(x, stella::Type::boolean(), second);
  const auto& equations = inference.constraints();
  require(equations.size() == 2 && equations[0].actual == equations[1].actual &&
          &equations[0].source == &first && &equations[1].source == &second &&
          equations[0].expected == stella::Type::nat() && equations[1].expected == stella::Type::boolean(),
          "each equation has its own source expression");
  const auto y = inference.fresh();
  stella::Substitution forward;
  forward.bind(*x.inferenceId(), y);
  forward.bind(*y.inferenceId(), stella::Type::nat());
  stella::Substitution reverse;
  reverse.bind(*y.inferenceId(), stella::Type::nat());
  reverse.bind(*x.inferenceId(), y);
  const auto xy = stella::Type::function(x, y);
  const auto nn = stella::Type::function(stella::Type::nat(), stella::Type::nat());
  require(forward.apply(xy) == nn && reverse.apply(xy) == nn, "composed substitutions");
  auto shared = x;
  for (int depth = 0; depth < 32; ++depth) shared = stella::Type::function(shared, shared);
  for (bool related : {true, false}) {
    stella::Substitution sub;
    sub.bind(related ? *x.inferenceId() : *y.inferenceId(), stella::Type::boolean());
    auto tree = sub.apply(shared);
    for (int depth = 0; depth < 32; ++depth) {
      const auto* fn = tree.asFunction();
      require(fn && fn->parameters.front().nodeIdentity() == fn->result.nodeIdentity(), "keep shared subtrees");
      const auto next = fn->result;
      tree = next;
    }
    require(tree == (related ? stella::Type::boolean() : x), "shared leaf substitution");
  }
  stella::Inference arrows;
  const auto input = arrows.fresh();
  const auto output = arrows.fresh();
  arrows.constrain(input, input, first);
  arrows.constrain(stella::Type::function(input, output), nn, first);
  auto solved = arrows.solve();
  require(solved.apply(input) == stella::Type::nat() && solved.apply(output) == stella::Type::nat(),
          "unify function components");
  arrows.constrain(output, stella::Type::boolean(), second);
  bool diagnosed = false;
  try {
    arrows.solve();
  } catch (const std::runtime_error& e) {
    const std::string message = e.what();
    diagnosed = message.find("ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION") != std::string::npos &&
                message.find("expected Bool") != std::string::npos && message.find("actual Nat") != std::string::npos &&
                message.find("second") != std::string::npos;
  }
  require(diagnosed, "conflict should report both types and the source of the failing equation");
  for (bool indirect : {false, true}) {
    stella::Inference cyclic;
    const auto a = cyclic.fresh();
    const auto b = cyclic.fresh();
    cyclic.constrain(a, a, first);
    if (indirect) cyclic.constrain(a, b, first);
    cyclic.constrain(stella::Type::function(a, stella::Type::nat()), indirect ? b : a, second);
    bool rejected = false;
    try {
      cyclic.solve();
    } catch (const std::runtime_error& e) {
      rejected = std::string(e.what()).find("ERROR_OCCURS_CHECK_INFINITE_TYPE") == 0;
    }
    require(rejected, "direct and indirect recursive types");
  }
  stella::Inference largeCycle;
  largeCycle.constrain(x, shared, first);
  try {
    largeCycle.solve();
    require(false, "shared cycle accepted");
  } catch (const std::runtime_error& e) {
    require(std::string(e.what()).find("ERROR_OCCURS_CHECK_INFINITE_TYPE") == 0, "bounded occurs diagnostic");
  }
  std::unique_ptr<Program> ast(pProgram("language core; extend with #type-reconstruction; "
      "fn identity(x : auto) -> auto { return x } fn main(n : Nat) -> Nat { return identity(n) }"));
  require(bool(ast), "parse inference example");
  const auto checked = stella::checkProgram(static_cast<const AProgram&>(*ast));
  require(checked.functions.at("identity") == nn, "later call refines earlier signature");
  std::unique_ptr<Program> underconstrained(pProgram("language core; extend with #type-reconstruction; "
      "fn main(x : auto) -> auto { return x }"));
  require(bool(underconstrained), "parse underconstrained program");
  const auto identityProgram = stella::checkProgram(static_cast<const AProgram&>(*underconstrained));
  const auto& identity = *identityProgram.functions.at("main").asFunction();
  require(identity.result.inferenceId() && identity.result == identity.parameters.front(),
          "identity retains one unconstrained variable shared by argument and result");
  stella::ProgramInfo universal;
  universal.extensions.insert("#universal-types");
  const auto rigid = stella::Type::parameter("T");
  TypeVar annotation("T");
  require(stella::readType(annotation, universal, {{"T", rigid}}) == rigid &&
          !(rigid == stella::Type::parameter("T")) && !(rigid == x), "rigid lexical identity");
  return 0;
}
