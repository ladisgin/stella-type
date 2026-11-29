#!/bin/sh
set -eu
. ./tests/check.sh

check natural-two ok 'extend with #natural-literals; fn main(n : Nat) -> Nat { return 2 }'
check natural-large ok 'extend with #natural-literals; fn main(n : Nat) -> Nat { return 12345678901234567890 }'
check natural-type ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'extend with #natural-literals; fn main(n : Nat) -> Bool { return 2 }'
check natural-disabled 'positive literal requires the #natural-literals extension' 'fn main(n : Nat) -> Nat { return 2 }'

check nested-functions ok 'extend with #nested-function-declarations;
fn main(n : Nat) -> Nat {
  fn loop(b : Bool) -> Nat { return if b then n else loop(true) }
  fn next(x : Nat) -> Nat { return loop(false) }
  return next(n)
}'
check nested-private ERROR_UNDEFINED_VARIABLE 'extend with #nested-function-declarations;
fn outer(n : Nat) -> Nat { fn local(x : Nat) -> Nat { return x } return local(n) }
fn main(n : Nat) -> Nat { return local(n) }'
check nested-forward ERROR_UNDEFINED_VARIABLE 'extend with #nested-function-declarations;
fn main(n : Nat) -> Nat {
  fn first(x : Nat) -> Nat { return later(x) }
  fn later(x : Nat) -> Nat { return x }
  return n
}'
check nested-main ERROR_MISSING_MAIN 'extend with #nested-function-declarations;
fn outer(x : Nat) -> Nat { fn main(n : Nat) -> Nat { return n } return x }'
check nested-disabled 'nested function requires the #nested-function-declarations extension' 'fn main(n : Nat) -> Nat { fn local(x : Nat) -> Nat { return x } return n }'

check functions-many ok 'extend with #nullary-functions, #multiparameter-functions;
fn zero() -> Nat { return 0 }
fn pick(b : Bool, n : Nat) -> Nat { return if b then n else zero() }
fn main(n : Nat) -> Nat { return pick(true, n) }'
check functions-higher ok 'extend with #multiparameter-functions; fn main(f : fn(Bool, Nat) -> Nat) -> Nat { return f(false, 0) }'
check functions-count ERROR_INCORRECT_NUMBER_OF_ARGUMENTS 'extend with #nullary-functions; fn main(f : fn() -> Nat) -> Nat { return f(absent) }'
check functions-second ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'extend with #multiparameter-functions; fn main(f : fn(Bool, Nat) -> Nat) -> Nat { return f(true, false) }'
check functions-main ERROR_INCORRECT_ARITY_OF_MAIN 'extend with #multiparameter-functions; fn main(x : Nat, y : Bool) -> Nat { return x }'
check functions-null-disabled 'nullary function requires the #nullary-functions extension' 'extend with #multiparameter-functions; fn zero() -> Nat { return 0 } fn main(n : Nat) -> Nat { return zero() }'
check functions-multi-disabled 'multiparameter function requires the #multiparameter-functions extension' 'extend with #nullary-functions; fn main(f : fn(Nat, Bool) -> Nat) -> Nat { return f(0, true) }'
check fix-nullary ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'extend with #fixpoint-combinator, #nullary-functions; fn main(f : fn() -> Nat) -> Nat { return fix(f) }'

check lambda-null ok 'extend with #nullary-functions; fn main(n : Nat) -> fn() -> Nat { return fn() { return n } }'
check lambda-many ok 'extend with #multiparameter-functions; fn main(n : Nat) -> fn(Bool, Nat) -> Nat { return fn(b : Bool, x : Nat) { return if b then x else n } }'
check lambda-infer-many ok 'extend with #multiparameter-functions; fn main(n : Nat) -> Bool { return (fn(x : Nat, b : Bool) { return b })(n, true) }'
check lambda-infer-null ok 'extend with #nullary-functions; fn main(n : Nat) -> Nat { return (fn() { return n })() }'
check lambda-count ERROR_UNEXPECTED_NUMBER_OF_PARAMETERS_IN_LAMBDA 'extend with #multiparameter-functions; fn main(n : Nat) -> fn(Nat) -> Nat { return fn(a : Bool, b : Nat) { return missing } }'
check lambda-count-null ERROR_UNEXPECTED_NUMBER_OF_PARAMETERS_IN_LAMBDA 'extend with #nullary-functions; fn main(n : Nat) -> fn() -> Nat { return fn(x : Bool) { return missing } }'
check lambda-second ERROR_UNEXPECTED_TYPE_FOR_PARAMETER 'extend with #multiparameter-functions; fn main(n : Nat) -> fn(Nat, Bool) -> Nat { return fn(x : Nat, y : Nat) { return missing } }'
check lambda-disabled 'nullary function requires the #nullary-functions extension' 'fn main(n : Nat) -> Nat { return (fn() { return n })() }'

check destructure-let ok 'extend with #structural-patterns, #let-bindings, #records, #pairs;
fn main(v : {Nat, {a : Nat, b : Bool}}) -> Nat { return let {x, {b = flag, a = y}} = v in if flag then x else y }'
check record-pattern-duplicate ERROR_DUPLICATE_RECORD_PATTERN_FIELDS 'extend with #structural-patterns, #records;
fn main(v : {a : Nat, b : Bool}) -> Nat { return match v { {a = x, a = y} => absent } }'
check tuple-pattern-shape ERROR_UNEXPECTED_PATTERN_FOR_TYPE 'extend with #structural-patterns, #pairs;
fn main(v : {Nat, Bool}) -> Nat { return match v { {x} => x } }'
check record-pattern-field ERROR_UNEXPECTED_PATTERN_FOR_TYPE 'extend with #structural-patterns, #records;
fn main(v : {a : Nat}) -> Nat { return match v { {b = x} => x } }'
check tuple-matrix-hole ERROR_NONEXHAUSTIVE_MATCH_PATTERNS 'extend with #structural-patterns, #pairs, #sum-types;
fn main(p : {Nat + Nat, Nat + Nat}) -> Nat { return match p { {inl(x), y} => x | {x, inl(y)} => y } }'
check tuple-matrix-full ok 'extend with #structural-patterns, #pairs, #sum-types;
fn main(p : {Nat + Nat, Nat + Nat}) -> Nat { return match p { {inl(x), y} => x | {x, inl(y)} => y | {inr(x), inr(y)} => x } }'
check record-matrix-full ok 'extend with #structural-patterns, #records, #sum-types;
fn main(p : {a : Nat + Nat, b : Nat}) -> Nat { return match p { {b = y, a = inl(x)} => x | {a = inr(x), b = y} => y } }'
check tuple-pattern-disabled ERROR_UNEXPECTED_PATTERN_FOR_TYPE 'extend with #pairs, #sum-types;
fn main(p : {Nat, Nat}) -> Nat { return match p { {x, y} => x } }'
check record-pattern-order ERROR_UNEXPECTED_PATTERN_FOR_TYPE 'extend with #structural-patterns, #records, #pairs;
fn main(p : {z : Nat, a : {b : Nat}}) -> Nat { return match p { {z = {x, y}, a = {b = x, b = y}} => 0 } }'

check list-pattern-cons ok 'extend with #structural-patterns, #lists;
fn main(xs : [Bool]) -> [Bool] { return match xs { [] => [] | cons(h,t) => if h then t else xs } }'
check list-pattern-fixed ok 'extend with #structural-patterns, #lists, #let-bindings, #pairs;
fn main(xs : [{Nat, Bool}]) -> Bool { return let [{n, b}, p] = xs in b }'
check list-pattern-lengths ok 'extend with #structural-patterns, #lists;
fn main(xs : [Nat]) -> Nat { return match xs { [] => 0 | [one] => one | cons(h, cons(second,t)) => second } }'
check list-pattern-length-hole ERROR_NONEXHAUSTIVE_MATCH_PATTERNS 'extend with #structural-patterns, #lists;
fn main(xs : [Nat]) -> Nat { return match xs { [] => 0 | [one, two] => two | cons(h,cons(j,t)) => j } }'
check list-pattern-finite ERROR_NONEXHAUSTIVE_MATCH_PATTERNS 'extend with #structural-patterns, #lists;
fn main(xs : [Nat]) -> Nat { return match xs { [] => 0 | [x] => x | [x,y] => y } }'
check list-pattern-subject ERROR_UNEXPECTED_PATTERN_FOR_TYPE 'extend with #structural-patterns; fn main(n : Nat) -> Nat { return match n { [] => n } }'
check list-pattern-bad-tail ERROR_UNEXPECTED_PATTERN_FOR_TYPE 'extend with #structural-patterns, #pairs, #lists;
fn main(xs : [Nat]) -> Nat { return match xs { cons(n, {x, y}) => n } }'

check nat-pattern ok 'extend with #structural-patterns; fn main(n : Nat) -> Nat { return match n { 0 => 0 | succ(p) => p } }'
check nat-pattern-literals ok 'extend with #structural-patterns; fn main(n : Nat) -> Nat { return match n { 0 => 0 | 1 => n | succ(succ(p)) => p } }'
check nat-pattern-hole ERROR_NONEXHAUSTIVE_MATCH_PATTERNS 'extend with #structural-patterns; fn main(n : Nat) -> Nat { return match n { 0 => 0 | succ(0) => 0 | 3 => 0 | succ(succ(succ(p))) => p } }'
check nat-pattern-large ERROR_NONEXHAUSTIVE_MATCH_PATTERNS 'extend with #structural-patterns; fn main(n : Nat) -> Nat { return match n { 0 => n | 2147483647 => n | 88888888888888888888888 => n } }'
check bool-pattern ok 'extend with #structural-patterns; fn main(b : Bool) -> Bool { return match b { true => false | false => true } }'
check bool-pattern-hole ERROR_NONEXHAUSTIVE_MATCH_PATTERNS 'extend with #structural-patterns; fn main(b : Bool) -> Bool { return match b { false => true | false => b } }'
check unit-pattern ok 'extend with #structural-patterns, #unit-type; fn main(u : Unit) -> Nat { return match u { unit => 0 } }'
check bool-pattern-type ERROR_UNEXPECTED_PATTERN_FOR_TYPE 'extend with #structural-patterns; fn main(n : Nat) -> Nat { return match n { true => n } }'
check succ-pattern-type ERROR_UNEXPECTED_PATTERN_FOR_TYPE 'extend with #structural-patterns; fn main(b : Bool) -> Nat { return match b { succ(p) => p } }'
check nat-pattern-type ERROR_UNEXPECTED_PATTERN_FOR_TYPE 'extend with #structural-patterns; fn main(b : Bool) -> Nat { return match b { 0 => 0 } }'
check unit-pattern-type ERROR_UNEXPECTED_PATTERN_FOR_TYPE 'extend with #structural-patterns; fn main(b : Bool) -> Nat { return match b { unit => 0 } }'
check bool-nat-matrix-hole ERROR_NONEXHAUSTIVE_MATCH_PATTERNS 'extend with #structural-patterns, #pairs; fn main(v : {Nat, Bool}) -> Nat { return match v { {0,b} => 0 | {succ(n),true} => n | {1,false} => 0 } }'

check nullary-label ok 'extend with #variants, #nullary-variant-labels; fn main(n : Nat) -> <| empty, value : Nat |> { return <| empty |> }'
check nullary-label-data ERROR_UNEXPECTED_DATA_FOR_NULLARY_LABEL 'extend with #variants, #nullary-variant-labels; fn main(n : Nat) -> <| empty |> { return <| empty = missing |> }'
check nullary-label-missing ERROR_MISSING_DATA_FOR_LABEL 'extend with #variants, #nullary-variant-labels, #unit-type; fn main(n : Nat) -> <| empty, value : Unit |> { return <| value |> }'
check nullary-label-equality ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'extend with #variants, #nullary-variant-labels, #unit-type; fn main(v : <| a |>) -> <| a : Unit |> { return v }'
check nullary-label-unknown ERROR_UNEXPECTED_VARIANT_LABEL 'extend with #variants, #nullary-variant-labels; fn main(n : Nat) -> <| empty |> { return <| other |> }'
check nullary-label-ambiguous ERROR_AMBIGUOUS_VARIANT_TYPE 'extend with #variants, #nullary-variant-labels, #let-bindings; fn main(n : Nat) -> Nat { return let v = <| empty |> in n }'
check nullary-label-disabled 'nullary label requires the #nullary-variant-labels extension' 'extend with #variants; fn main(n : Nat) -> <| empty |> { return <| empty |> }'

check label-patterns ok 'extend with #variants, #nullary-variant-labels;
fn main(v : <| empty, number : Nat |>) -> Nat { return match v { <| empty |> => 0 | <| number = n |> => n } }'
check label-pattern-extra ERROR_UNEXPECTED_NON_NULLARY_VARIANT_PATTERN 'extend with #variants, #nullary-variant-labels;
fn main(v : <| empty |>) -> Nat { return match v { <| empty = true |> => missing } }'
check label-pattern-missing ERROR_UNEXPECTED_NULLARY_VARIANT_PATTERN 'extend with #variants, #nullary-variant-labels, #unit-type;
fn main(v : <| empty, value : Unit |>) -> Nat { return match v { <| value |> => missing } }'
check label-pattern-unknown ERROR_UNEXPECTED_PATTERN_FOR_TYPE 'extend with #variants, #nullary-variant-labels;
fn main(v : <| empty |>) -> Nat { return match v { <| absent |> => 0 } }'
check label-pattern-hole ERROR_NONEXHAUSTIVE_MATCH_PATTERNS 'extend with #variants, #nullary-variant-labels;
fn main(v : <| empty, value : Nat |>) -> Nat { return match v { <| value = n |> => n } }'
check label-pattern-nested ok 'extend with #variants, #nullary-variant-labels, #structural-patterns;
fn main(v : <| empty, value : Bool |>) -> Nat { return match v { <| value = false |> => 0 | <| empty |> => 0 | <| value = true |> => 0 } }'
check label-pattern-nested-hole ERROR_NONEXHAUSTIVE_MATCH_PATTERNS 'extend with #variants, #nullary-variant-labels, #structural-patterns;
fn main(v : <| empty, value : Bool |>) -> Nat { return match v { <| value = false |> => 0 | <| empty |> => 0 } }'

check letrec-self ok 'extend with #letrec-bindings, #pattern-ascriptions;
fn main(n : Nat) -> Nat { return letrec loop as fn(Nat) -> Nat = fn(k : Nat) { return if Nat::iszero(k) then n else loop(Nat::pred(k)) } in loop(n) }'
check letrec-mutual ok 'extend with #letrec-bindings, #pattern-ascriptions;
fn main(n : Nat) -> Bool { return letrec even as fn(Nat) -> Bool = fn(k : Nat) { return if Nat::iszero(k) then true else odd(Nat::pred(k)) }, odd as fn(Nat) -> Bool = fn(k : Nat) { return if Nat::iszero(k) then false else even(Nat::pred(k)) } in even(n) }'
check letrec-shadow ok 'extend with #letrec-bindings, #pattern-ascriptions;
fn main(n : Nat) -> Bool { return letrec n as Bool = if n then false else true in n }'
check letrec-context ok 'extend with #letrec-bindings, #pattern-ascriptions, #sum-types, #lists;
fn main(n : Nat) -> [Nat] { return letrec s as Nat + Bool = inl(n) in [] }'
check letrec-bad-definition ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'extend with #letrec-bindings, #pattern-ascriptions;
fn main(n : Nat) -> Nat { return letrec f as Bool = n in missing }'
check letrec-bad-body ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'extend with #letrec-bindings, #pattern-ascriptions;
fn main(n : Nat) -> Bool { return letrec k as Nat = n in k }'
check letrec-private ERROR_UNDEFINED_VARIABLE 'extend with #letrec-bindings, #pattern-ascriptions;
fn main(b : Bool) -> Nat { return if b then (letrec local as Nat = 0 in local) else local }'
check letrec-disabled 'letrec requires the #letrec-bindings extension' 'extend with #pattern-ascriptions; fn main(n : Nat) -> Nat { return letrec k as Nat = n in k }'
check letrec-ascription-disabled 'recursive binding annotation requires the #pattern-ascriptions extension' 'extend with #letrec-bindings; fn main(n : Nat) -> Nat { return letrec k as Nat = n in k }'
check letrec-unannotated 'letrec requires a variable with a type annotation' 'extend with #letrec-bindings, #pattern-ascriptions; fn main(n : Nat) -> Nat { return letrec k = n in k }'
check letrec-duplicate 'duplicate recursive binding k' 'extend with #letrec-bindings, #pattern-ascriptions; fn main(n : Nat) -> Nat { return letrec k as Nat = 0, k as Bool = false in n }'
