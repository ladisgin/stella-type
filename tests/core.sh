#!/bin/sh
set -eu
. ./tests/check.sh

check declarations ok 'fn main(f : fn(Nat) -> Bool) -> fn(Nat) -> Bool { return f }
fn helper(x : Bool) -> Bool { return x }'
check missing-main ERROR_MISSING_MAIN 'fn helper(x : Nat) -> Nat { return x }'
check main-arity ERROR_INCORRECT_ARITY_OF_MAIN 'fn main() -> Nat { return 0 }'

check identity ok 'fn main(x : Nat) -> Nat { return x }'
check unbound ERROR_UNDEFINED_VARIABLE 'fn main(x : Nat) -> Nat { return y }'
check parameter-does-not-leak ERROR_UNDEFINED_VARIABLE 'fn helper(x : Nat) -> Nat { return x }
fn main(y : Nat) -> Nat { return x }'

check zero ok 'fn main(x : Bool) -> Nat { return 0 }'
check true ok 'fn main(x : Nat) -> Bool { return true }'
check false ok 'fn main(x : Nat) -> Bool { return false }'
check wrong-result ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'fn main(x : Nat) -> Nat { return false }'
check wrong-variable-type ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'fn main(x : Nat) -> Bool { return x }'
check first-body-error ERROR_UNDEFINED_VARIABLE 'fn bad(x : Nat) -> Nat { return missing }
fn main(x : Bool) -> Nat { return false }'

check if-valid ok 'fn main(b : Bool) -> Nat { return if b then 0 else 0 }'
check if-condition ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'fn main(n : Nat) -> Nat { return if n then x else y }'
check if-then ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'fn main(b : Bool) -> Nat { return if b then false else missing }'
check if-else ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'fn main(b : Bool) -> Nat { return if b then 0 else true }'

check succ ok 'fn main(n : Nat) -> Nat { return succ(0) }'
check pred ok 'fn main(n : Nat) -> Nat { return Nat::pred(0) }'
check iszero ok 'fn main(n : Nat) -> Bool { return Nat::iszero(0) }'
check succ-bool ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'fn main(n : Nat) -> Nat { return succ(false) }'
check pred-bool ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'fn main(n : Nat) -> Nat { return Nat::pred(false) }'
check iszero-bool ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'fn main(n : Nat) -> Bool { return Nat::iszero(false) }'

check lambda-capture ok 'fn main(n : Nat) -> fn(Bool) -> Nat { return fn(b : Bool) { return n } }'
check lambda-shadow ok 'fn main(n : Nat) -> fn(Bool) -> Bool { return fn(n : Bool) { return n } }'
check lambda-shape ERROR_UNEXPECTED_LAMBDA 'fn main(n : Nat) -> Nat { return fn(b : Bool) { return absent } }'
check lambda-parameter ERROR_UNEXPECTED_TYPE_FOR_PARAMETER 'fn main(n : Nat) -> fn(Nat) -> Bool { return fn(b : Bool) { return absent } }'
check lambda-result ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'fn main(n : Nat) -> fn(Nat) -> Bool { return fn(x : Nat) { return x } }'

check higher-order ok 'fn twice(f : fn(Nat) -> Nat) -> fn(Nat) -> Nat { return fn(n : Nat) { return f(f(n)) } }
fn main(n : Nat) -> Nat { return twice(fn(x : Nat) { return succ(x) })(n) }'
check recursive-call ok 'fn loop(n : Nat) -> Bool { return if Nat::iszero(n) then true else loop(Nat::pred(n)) }
fn main(n : Nat) -> Bool { return loop(n) }'
check inferred-if-callee ok 'fn main(b : Bool) -> Bool { return (if b then fn(x : Nat) { return Nat::iszero(x) } else fn(y : Nat) { return false })(0) }'
check not-a-function ERROR_NOT_A_FUNCTION 'fn main(n : Nat) -> Nat { return n(missing) }'
check bad-call-argument ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'fn main(f : fn(Nat) -> Bool) -> Bool { return f(false) }'
check nullary-call ERROR_INCORRECT_NUMBER_OF_ARGUMENTS 'fn main(f : fn(Nat) -> Bool) -> Bool { return f() }'

check rec-bool ok 'fn main(n : Nat) -> Bool { return Nat::rec(n, false, fn(i : Nat) { return fn(acc : Bool) { return if acc then true else Nat::iszero(i) } }) }'
check rec-count ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'fn main(b : Bool) -> Bool { return Nat::rec(b, missing, missing) }'
check rec-base ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'fn main(n : Nat) -> Bool { return Nat::rec(n, 0, missing) }'
check rec-step-parameter ERROR_UNEXPECTED_TYPE_FOR_PARAMETER 'fn main(n : Nat) -> Bool { return Nat::rec(n, true, fn(i : Nat) { return fn(acc : Nat) { return true } }) }'
check rec-step-result ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'fn main(n : Nat) -> Bool { return Nat::rec(n, true, fn(i : Nat) { return fn(acc : Bool) { return 0 } }) }'
check rec-inferred-function ok 'fn main(n : Nat) -> Bool {
  return Nat::rec(n, fn(x : Bool) { return x }, fn(i : Nat) { return fn(f : fn(Bool) -> Bool) { return f } })(true)
}'

check fix-endo ok 'extend with #fixpoint-combinator;
fn main(f : fn(Bool) -> Bool) -> Bool { return fix(f) }'
check fix-higher-order ok 'extend with #fixpoint-combinator;
fn main(n : Nat) -> Nat { return fix(fn(self : fn(Nat) -> Nat) { return fn(x : Nat) { return self(x) } })(n) }'
check fix-different-types ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'extend with #fixpoint-combinator;
fn main(f : fn(Nat) -> Bool) -> Nat { return fix(f) }'
check fix-number ERROR_NOT_A_FUNCTION 'extend with #fixpoint-combinator;
fn main(n : Nat) -> Nat { return fix(0) }'
check fix-disabled 'fix requires the #fixpoint-combinator extension' 'fn main(f : fn(Bool) -> Bool) -> Bool { return fix(f) }'
