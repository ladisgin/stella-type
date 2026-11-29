#!/bin/sh
set -eu
. ./tests/check.sh

check auto-gate 'auto requires the #type-reconstruction extension' 'fn main(x : auto) -> Nat { return 0 }'

check infer-cross ok 'extend with #type-reconstruction; fn id(x : auto) -> auto { return x } fn main(n : Nat) -> Nat { return id(n) }'
check infer-cross-conflict ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'extend with #type-reconstruction; fn id(x : auto) -> auto { return x } fn a(x : Nat) -> Nat { return id(x) } fn main(b : Bool) -> Bool { return id(b) }'
check infer-higher ok 'extend with #type-reconstruction; fn main(f : auto) -> Nat { return f(0) }'
check infer-lambda ok 'extend with #type-reconstruction; fn main(n : Nat) -> Nat { return (fn(x : auto) { return x })(n) }'
check infer-self ERROR_OCCURS_CHECK_INFINITE_TYPE 'extend with #type-reconstruction; fn main(f : auto) -> auto { return f(f) }'
check infer-order ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'extend with #type-reconstruction; fn bad(n : Nat) -> Bool { return n } fn main(x : Nat) -> Nat { return missing }'

check infer-nullary-gate 'nullary function requires the #nullary-functions extension' 'extend with #type-reconstruction; fn main(f : auto) -> Nat { return f() }'
check infer-multi-gate 'multiparameter function requires the #multiparameter-functions extension' 'extend with #type-reconstruction; fn main(f : auto) -> Nat { return f(0, true) }'
check infer-nullary ok 'extend with #type-reconstruction, #nullary-functions; fn main(f : auto) -> Nat { return f() }'
check infer-multi ok 'extend with #type-reconstruction, #multiparameter-functions; fn main(f : auto) -> Nat { return f(0, true) }'

check infer-succ ok 'extend with #type-reconstruction; fn main(x : auto) -> Nat { return succ(x) }'
check infer-if-use ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'extend with #type-reconstruction; fn main(x : auto) -> Nat { return if x then succ(x) else 0 }'
check infer-if-branches ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'extend with #type-reconstruction; fn main(b : auto) -> auto { return if b then 0 else false }'
check infer-nat-rec ok 'extend with #type-reconstruction; fn main(x : auto) -> Nat { return Nat::rec(x, 0, fn(i : auto) { return fn(r : auto) { return succ(r) } }) }'
check infer-nat-rec-step ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'extend with #type-reconstruction; fn main(x : auto) -> Nat { return Nat::rec(x, 0, fn(i : auto) { return fn(r : auto) { return Nat::iszero(r) } }) }'

check infer-let ok 'extend with #type-reconstruction, #let-bindings, #type-ascriptions; fn main(x : auto) -> Nat { return let y = x in y as Nat }'
check infer-let-alias ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'extend with #type-reconstruction, #let-bindings, #type-ascriptions; fn main(x : auto) -> Nat { return let y = x as Bool in succ(x) }'
check infer-unit ok 'extend with #type-reconstruction, #unit-type; fn main(x : auto) -> auto { return unit }'
check infer-unit-mismatch ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'extend with #type-reconstruction, #unit-type; fn main(x : Nat) -> Nat { return unit }'
check infer-fix ok 'extend with #type-reconstruction, #fixpoint-combinator; fn main(f : auto) -> Nat { return fix(f) }'
check infer-fix-conflict ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'extend with #type-reconstruction, #fixpoint-combinator; fn main(f : fn(Nat) -> Bool) -> auto { return fix(f) }'

check infer-projection ok 'extend with #type-reconstruction, #pairs; fn main(p : auto) -> Nat { return succ(p.2) }'
check infer-pair ok 'extend with #type-reconstruction, #pairs; fn main(x : auto) -> {Nat, Bool} { return {x, true} }'
check infer-pair-conflict ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'extend with #type-reconstruction, #pairs; fn main(p : auto) -> Nat { return if p.2 then succ(p.2) else 0 }'
check infer-projection-type ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'extend with #type-reconstruction, #pairs; fn main(n : Nat) -> auto { return n.1 }'
check infer-pair-index ERROR_TUPLE_INDEX_OUT_OF_BOUNDS 'extend with #type-reconstruction, #pairs; fn main(x : auto) -> Nat { return x.3 }'

check infer-pair-position ok 'extend with #type-reconstruction, #pairs; fn snd(p : auto) -> Nat { return succ(p.2) } fn main(n : Nat) -> Nat { return snd({true,n}) }'

check infer-inl ok 'extend with #type-reconstruction, #sum-types, #type-ascriptions; fn main(n : Nat) -> Nat + Bool { return inl(n) as (Nat + (auto)) }'
check infer-inr ok 'extend with #type-reconstruction, #sum-types; fn main(b : Bool) -> Nat + Bool { return inr(b) }'
check infer-sum-match ok 'extend with #type-reconstruction, #sum-types; fn main(s : auto) -> Nat { return match s { inl(n) => succ(n) | inr(b) => if b then 0 else 0 } }'
check infer-sum-match-conflict ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'extend with #type-reconstruction, #sum-types; fn main(s : Nat + Bool) -> Nat { return match s { inl(x) => x | inr(b) => succ(b) } }'
check infer-sum-after-variable ok 'extend with #type-reconstruction, #sum-types; fn main(s : auto) -> Nat { return match s { whole => 0 | inl(n) => succ(n) | inr(b) => if b then 0 else 0 } }'
check infer-repeated-inl-conflict ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'extend with #type-reconstruction, #sum-types; fn main(s : auto) -> Nat { return match s { inl(x) => succ(x) | inl(y) => if y then 0 else 0 } }'

check infer-empty-list ok 'extend with #type-reconstruction, #lists, #let-bindings; fn main(n : Nat) -> Nat { return let xs = [] in succ(List::head(xs)) }'
check infer-list-tail ok 'extend with #type-reconstruction, #lists; fn main(xs : auto) -> [Bool] { return cons(true, List::tail(xs)) }'
check infer-list-isempty ok 'extend with #type-reconstruction, #lists; fn main(xs : auto) -> Bool { return List::isempty(xs) }'
check infer-list-mixed ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'extend with #type-reconstruction, #lists; fn main(n : Nat) -> auto { return [0, true] }'
check infer-cons-conflict ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'extend with #type-reconstruction, #lists; fn main(n : Nat) -> auto { return cons(n, [false]) }'
check infer-list-cycle ERROR_OCCURS_CHECK_INFINITE_TYPE 'extend with #type-reconstruction, #lists; fn main(x : auto) -> auto { return cons(x,x) }'

check infer-record ok 'extend with #type-reconstruction, #records; fn main(r : {a : auto, b : Bool}) -> Nat { return succ(r.a) }'
check infer-record-conflict ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'extend with #type-reconstruction, #records; fn main(r : {a : auto}) -> Nat { return if r.a then succ(r.a) else 0 }'
check infer-open-record ok 'extend with #type-reconstruction, #records; fn read(r : auto) -> Nat { return if r.b then r.a else 0 } fn main(n : Nat) -> Nat { return read({a = n, extra = n, b = true}) }'
check infer-record-nested ok 'extend with #type-reconstruction, #records; fn main(r : auto) -> Nat { return succ(r.nested.value) }'
check infer-record-literal ok 'extend with #type-reconstruction, #records; fn main(x : auto) -> {a : Bool} { return {a = x} }'
check infer-record-no-field ERROR_UNEXPECTED_FIELD_ACCESS 'extend with #type-reconstruction, #records; fn read(r : auto) -> Nat { return r.a } fn main(n : Nat) -> Nat { return read({b = n}) }'
cp "$tmp/err" "$tmp/deferred-field-error"
check known-record-no-field ERROR_UNEXPECTED_FIELD_ACCESS 'extend with #type-reconstruction, #records; fn main(r : {b : Nat}) -> Nat { return r.a }'
cmp "$tmp/err" "$tmp/deferred-field-error"
check infer-record-cycle ERROR_OCCURS_CHECK_INFINITE_TYPE 'extend with #type-reconstruction, #records; fn main(r : auto) -> auto { return if true then r else r.a }'

check infer-underconstrained ok 'extend with #type-reconstruction; fn main(x : auto) -> auto { return x }'
check infer-open-sum ok 'extend with #sum-types, #let-bindings, #type-reconstruction; fn main(n : Nat) -> Nat { return let v = inl(n) in n }'
check ordinary-open-sum ERROR_AMBIGUOUS_SUM_TYPE 'extend with #sum-types, #let-bindings; fn main(n : Nat) -> Nat { return let v = inl(n) in n }'

check free-type-name ERROR_UNDEFINED_TYPE_VARIABLE 'extend with #universal-types; fn main(T : Nat) -> T { return T }'
check nested-free-name ERROR_UNDEFINED_TYPE_VARIABLE 'extend with #universal-types, #lists; fn main(xs : [T]) -> Nat { return 0 }'
check named-reconstruction ok 'extend with #type-reconstruction; fn main(x : T) -> Nat { return succ(x) }'

check forall-alpha ok 'extend with #universal-types; fn main(f : forall X. fn(X) -> X) -> forall Y. fn(Y) -> Y { return f }'
check forall-shadow ok 'extend with #universal-types; fn main(f : forall X. forall X. fn(X) -> X) -> forall A. forall B. fn(B) -> B { return f }'
check forall-bound-level ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'extend with #universal-types; fn main(f : forall X. forall Y. fn(X) -> Y) -> forall X. forall X. fn(X) -> X { return f }'
check forall-free ERROR_UNDEFINED_TYPE_VARIABLE 'extend with #universal-types; fn main(f : forall X. fn(Z) -> X) -> Nat { return 0 }'
check forall-arity ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'extend with #universal-types; fn main(f : forall X,Y. Nat) -> forall X. Nat { return f }'

check generic-declaration ok 'extend with #universal-types; generic fn identity[T](x : T) -> T { return x } fn main(n : Nat) -> forall A. fn(A) -> A { return identity }'
check generic-rigid ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'extend with #universal-types; generic fn bad[T](x : T) -> Nat { return x } fn main(n : Nat) -> Nat { return n }'
check generic-no-leak ERROR_UNDEFINED_TYPE_VARIABLE 'extend with #universal-types; generic fn identity[T](x : T) -> T { return x } fn main(n : T) -> Nat { return 0 }'
check generic-gate 'generic function requires the #universal-types extension' 'generic fn identity[T](x : T) -> T { return x } fn main(n : Nat) -> Nat { return n }'

check type-abstraction-const ok 'extend with #universal-types; generic fn const[X](x : X) -> forall Y. fn(Y) -> X { return generic [Y] fn(y : Y) { return x } } fn main(n : Nat) -> forall A. fn(A) -> forall B. fn(B) -> A { return const }'

check type-abstraction-context ok 'extend with #universal-types, #sum-types; fn main(n : Nat) -> forall T. fn(T) -> T + Nat { return generic [A] fn(x : A) { return inl(x) } }'
check type-abstraction-shadow ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'extend with #universal-types; generic fn bad[X](x : X) -> forall Y. fn(Y) -> Y { return generic [X] fn(b : X) { return x } } fn main(n : Nat) -> Nat { return n }'
check type-abstraction-count ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'extend with #universal-types; fn main(n : Nat) -> forall X. Nat { return generic [A,B] n }'
check type-abstraction-gate 'generic abstraction requires the #universal-types extension' 'fn main(n : Nat) -> Nat { return generic [X] n }'

check specialize-id ok 'extend with #universal-types; generic fn identity[T](x : T) -> T { return x } fn main(n : Nat) -> Nat { return identity[Nat](n) }'
check specialize-many ok 'extend with #universal-types; generic fn const[X,Y](x : X) -> fn(Y) -> X { return fn(y : Y) { return x } } fn main(n : Nat) -> Nat { return const[Nat,Bool](n)(false) }'
check specialize-curried ok 'extend with #universal-types; generic fn const[X](x : X) -> forall Y. fn(Y) -> X { return generic [Y] fn(y : Y) { return x } } fn main(n : Nat) -> Nat { return const[Nat](n)[Bool](false) }'
check specialize-arity ERROR_INCORRECT_NUMBER_OF_TYPE_ARGUMENTS 'extend with #universal-types; generic fn const[X,Y](x : X) -> X { return x } fn main(n : Nat) -> Nat { return const[Nat](n) }'
check specialize-result ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'extend with #universal-types; generic fn identity[T](x : T) -> T { return x } fn main(n : Nat) -> Bool { return identity[Nat](n) }'
check specialize-lexical ok 'extend with #universal-types; generic fn identity[T](x : T) -> T { return x } generic fn use[U](x : U) -> U { return identity[U](x) } fn main(n : Nat) -> Nat { return use[Nat](n) }'

check specialize-shape-before-name ERROR_NOT_A_GENERIC_FUNCTION 'extend with #universal-types; fn plain(x : Nat) -> Nat { return x } fn main(n : Nat) -> Nat { return plain[Missing](n) }'
check specialize-arity-before-name ERROR_INCORRECT_NUMBER_OF_TYPE_ARGUMENTS 'extend with #universal-types; generic fn identity[X](x : X) -> X { return x } fn main(n : Nat) -> Nat { return identity[Missing,Bool](n) }'
check specialize-free-name ERROR_UNDEFINED_TYPE_VARIABLE 'extend with #universal-types; generic fn identity[X](x : X) -> X { return x } fn main(n : Nat) -> Nat { return identity[Missing](n) }'
check specialize-callee-first ERROR_UNDEFINED_VARIABLE 'extend with #universal-types; fn main(n : Nat) -> Nat { return missing[Missing](n) }'

check impredicative-argument-conflict ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'extend with #universal-types;
generic fn identity[T](x : T) -> T { return x }
fn main(n : Nat) -> Nat { return identity[forall A. fn(A) -> A](n)[Nat](n) }'

# Each pair reuses its predecessor twice, so the inferred type has only 30 distinct pair nodes.
bindings='let a0 = succ(n) in'
i=1
while [ "$i" -le 30 ]; do
  previous=$((i - 1))
  bindings="$bindings let a$i = {a$previous, a$previous} in"
  i=$((i + 1))
done
check shared-pair-types ok "extend with #type-reconstruction, #pairs, #let-bindings;
fn main(n : auto) -> Nat { return $bindings let x = if true then a30 else a30 in n }"

check shared-pair-conflict ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION "extend with #type-reconstruction, #pairs, #let-bindings;
fn main(n : auto) -> Nat { return $bindings a30 }"
grep -Fq '...' "$tmp/err"
test "$(wc -c < "$tmp/err")" -lt 2048

check ordinary-shared-pair-conflict ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION "extend with #pairs, #let-bindings;
fn main(n : Nat) -> Nat { return $bindings a10 }"
grep -Fq '...' "$tmp/err"
test "$(wc -c < "$tmp/err")" -lt 2048

check reconstruction-mode-off 'auto requires the #type-reconstruction extension' 'extend with #universal-types; fn main(n : auto) -> Nat { return n }'
check universal-mode-off 'generic function requires the #universal-types extension' 'extend with #type-reconstruction; generic fn id[X](x : X) -> X { return x } fn main(n : Nat) -> Nat { return n }'

check_first() {
  check "$@"
  if ! awk -v code="$2:" 'NF { exit ($1 != code) }' "$tmp/err"; then
    echo "$1: first diagnostic must start with $2" >&2
    exit 1
  fi
}

check_first accept-occurs-first ERROR_OCCURS_CHECK_INFINITE_TYPE 'extend with #type-reconstruction; fn bad(f : auto) -> auto { return f(f) } fn main(n : Nat) -> Nat { return missing }'
check_first accept-not-generic-first ERROR_NOT_A_GENERIC_FUNCTION 'extend with #universal-types; fn main(n : Nat) -> Nat { return n[Unbound](missing) }'
check_first accept-arity-first ERROR_INCORRECT_NUMBER_OF_TYPE_ARGUMENTS 'extend with #universal-types; generic fn id[X](x : X) -> X { return x } fn main(n : Nat) -> Nat { return id[Unbound,Nat](missing) }'
check_first accept-undefined-type-first ERROR_UNDEFINED_TYPE_VARIABLE 'extend with #universal-types; generic fn id[X](x : X) -> X { return x } fn main(n : Nat) -> Nat { return id[Unbound](missing) }'
