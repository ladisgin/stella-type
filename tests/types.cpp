#include "type.hpp"

#include <iostream>

int main() {
  using stella::Type;
  const Type nat = Type::nat();
  const Type boolean = Type::boolean();
  const Type identity = Type::function(nat, nat);
  const Type predicate = Type::function(nat, boolean);

  if (!(nat == Type::nat()) || !(boolean == Type::boolean()) || nat == boolean ||
      nat == identity || identity == nat) {
    std::cerr << "incorrect equality for primitive types\n";
    return 1;
  }
  if (!(identity == Type::function(Type::nat(), Type::nat())) ||
      identity == predicate || identity == Type::function(boolean, nat)) {
    std::cerr << "function equality must compare both parameter and result\n";
    return 1;
  }
  if (nat.toString() != "Nat" || boolean.toString() != "Bool" ||
      identity.toString() != "fn(Nat) -> Nat" ||
      predicate.toString() != "fn(Nat) -> Bool") {
    std::cerr << "incorrect spelling of a Stella type\n";
    return 1;
  }
  const Type higherOrder = Type::function(predicate, identity);
  const Type equivalent = Type::function(Type::function(nat, boolean), Type::function(nat, nat));
  if (!(higherOrder == equivalent) || higherOrder == Type::function(identity, predicate) ||
      higherOrder.toString() != "fn(fn(Nat) -> Bool) -> fn(Nat) -> Nat") {
    std::cerr << "incorrect higher-order function type\n";
    return 1;
  }
  const Type binary = Type::function({nat, boolean}, nat);
  const Type nullary = Type::function(std::vector<Type>{}, nat);
  if (binary.toString() != "fn(Nat, Bool) -> Nat" || nullary.toString() != "fn() -> Nat" ||
      binary == Type::function({boolean, nat}, nat) || identity == nullary) {
    std::cerr << "incorrect function arity or parameter order\n";
    return 1;
  }
  const Type labels = Type::variant({{"b", nat}, {"a", std::nullopt}});
  if (labels.toString() != "<|a, b : Nat|>" ||
      !(labels == Type::variant({{"a", std::nullopt}, {"b", nat}}))) {
    std::cerr << "incorrect spelling or equality of variant labels\n";
    return 1;
  }
  const Type a = Type::parameter("A");
  const Type t = Type::parameter("T");
  const auto quantified = Type::universal({a}, a);
  if (Type::sum(quantified, nat).diagnosticString() != "(forall A. A) + Nat" ||
      Type::universal({a}, Type::sum(a, nat)).diagnosticString() != "forall A. A + Nat" ||
      Type::reference(quantified).diagnosticString() != "&(forall A. A)") {
    std::cerr << "diagnostics must preserve the scope of forall\n";
    return 1;
  }
  const auto nested = Type::universal({t}, Type::function(a, t));
  const auto generic = Type::universal({a}, nested);
  const auto instantiated = generic.asUniversal()->instantiate({t});
  const auto* inner = instantiated.asUniversal();
  if (!inner || inner->parameters[0] == t || !(inner->body.asFunction()->parameters[0] == t) ||
      !(inner->body.asFunction()->result == inner->parameters[0]) || instantiated.toString() != "forall T_1. fn(T) -> T_1") {
    std::cerr << "a free type argument was captured by a nested binder\n";
    return 1;
  }
  const auto two = Type::universal({a, t}, Type::function(a, t));
  if (!(two.asUniversal()->instantiate({t, a}) == Type::function(t, a))) {
    std::cerr << "type arguments must be substituted simultaneously\n";
    return 1;
  }
  const auto nestedFunction = [](Type leaf) {
    for (int depth = 0; depth < 32; ++depth) {
      leaf = Type::function(leaf, leaf);
    }
    return leaf;
  };
  const Type shared = nestedFunction(nat);
  if (!(shared == nestedFunction(nat)) || shared == nestedFunction(boolean)) {
    std::cerr << "structural equality must compare the leaves of shared function types\n";
    return 1;
  }
}
