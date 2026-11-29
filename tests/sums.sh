#!/bin/sh
set -eu
. ./tests/check.sh

check sum-left ok 'extend with #sum-types; fn main(n : Nat) -> Nat + Bool { return inl(n) }'
check sum-right ok 'extend with #sum-types; fn main(n : Nat) -> Nat + Bool { return inr(false) }'
check sum-left-bad ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'extend with #sum-types; fn main(n : Nat) -> Nat + Bool { return inl(true) }'
check sum-right-bad ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'extend with #sum-types; fn main(n : Nat) -> Nat + Bool { return inr(0) }'
check sum-shape ERROR_UNEXPECTED_INJECTION 'extend with #sum-types; fn main(n : Nat) -> Bool { return inl(absent) }'
check sum-ambiguous ERROR_AMBIGUOUS_SUM_TYPE 'extend with #sum-types, #let-bindings; fn main(n : Nat) -> Nat { return let x = inr(true) in n }'
check sum-order ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'extend with #sum-types; fn main(x : Nat + Bool) -> Bool + Nat { return x }'
check sum-nested ok 'extend with #sum-types, #type-ascriptions; fn main(n : Nat) -> Nat + (Bool + Nat) { return inr(inl(false)) as (Nat + (Bool + Nat)) }'
check sum-type-disabled 'sum type requires the #sum-types extension' 'fn main(x : Nat + Bool) -> Nat { return 0 }'
check sum-value-disabled 'injection requires the #sum-types extension' 'fn main(n : Nat) -> Nat { return inr(n) }'

check variant-value ok 'extend with #variants; fn main(n : Nat) -> <| n : Nat, b : Bool |> { return <| b = true |> }'
check variant-payload ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'extend with #variants; fn main(n : Nat) -> <| n : Nat |> { return <| n = false |> }'
check variant-label ERROR_UNEXPECTED_VARIANT_LABEL 'extend with #variants; fn main(n : Nat) -> <| n : Nat |> { return <| b = missing |> }'
check variant-duplicate ERROR_DUPLICATE_VARIANT_TYPE_FIELDS 'extend with #variants; fn main(x : <| a : Bool, a : Nat |>) -> Nat { return 0 }'
check variant-order ok 'extend with #variants; fn main(x : <| a : Bool, b : Nat |>) -> <| b : Nat, a : Bool |> { return x }'
check variant-not-record ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'extend with #variants, #records; fn main(x : <| a : Nat |>) -> {a : Nat} { return x }'
check variant-type-disabled 'variant type requires the #variants extension' 'fn main(x : <| a : Nat |>) -> Nat { return 0 }'
check variant-value-disabled 'variant requires the #variants extension' 'fn main(n : Nat) -> Nat { return <| a = n |> }'

check variant-no-context ERROR_AMBIGUOUS_VARIANT_TYPE 'extend with #variants, #let-bindings;
fn main(n : Nat) -> Nat { return let tag = <| n = n |> in n }'
check variant-wrong-shape ERROR_UNEXPECTED_VARIANT 'extend with #variants;
fn main(n : Nat) -> Nat { return <| n = unknown |> }'
check variant-record-shape ERROR_UNEXPECTED_VARIANT 'extend with #variants, #records;
fn main(n : Nat) -> {n : Nat} { return <| n = n |> }'
check variant-ascribed ok 'extend with #variants, #let-bindings, #type-ascriptions;
fn main(n : Nat) -> <| n : Nat, b : Bool |> { return let tag = <| n = n |> as <| n : Nat, b : Bool |> in tag }'

check sum-match ok 'extend with #sum-types; fn main(s : Nat + Bool) -> Bool {
  return match s { inl(n) => Nat::iszero(n) | inr(b) => b }
}'
check match-scope ERROR_UNDEFINED_VARIABLE 'extend with #sum-types; fn main(s : Nat + Bool) -> Nat {
  return match s { inl(n) => n | inr(b) => n }
}'
check match-shadow ok 'extend with #sum-types; fn main(s : Nat + Bool) -> Nat {
  return match s { inl(s) => succ(s) | inr(s) => if s then 0 else 0 }
}'
check match-infer-result ok 'extend with #sum-types, #let-bindings; fn main(s : Nat + Bool) -> Bool {
  return let b = match s { inl(n) => Nat::iszero(n) | inr(v) => v } in b
}'
check match-result-conflict ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'extend with #sum-types, #let-bindings; fn main(s : Nat + Bool) -> Nat {
  return let r = match s { inl(n) => n | inr(b) => b } in 0
}'
check match-forwards-expected ok 'extend with #sum-types; fn main(s : Nat + Bool) -> Bool + Nat {
  return match s { inl(n) => inr(n) | inr(b) => inl(b) }
}'
check match-wrong-pattern ERROR_UNEXPECTED_PATTERN_FOR_TYPE 'extend with #sum-types; fn main(n : Nat) -> Bool {
  return match n { inl(x) => absent | inr(y) => false }
}'

check variant-match ok 'extend with #variants; fn main(t : <| n : Nat, b : Bool |>) -> Bool {
  return match t { <| b = v |> => v | <| n = v |> => Nat::iszero(v) }
}'
check variant-match-unknown ERROR_UNEXPECTED_PATTERN_FOR_TYPE 'extend with #variants; fn main(t : <| n : Nat |>) -> Nat {
  return match t { <| b = x |> => missing }
}'
check variant-match-scope ERROR_UNDEFINED_VARIABLE 'extend with #variants; fn main(t : <| n : Nat, b : Bool |>) -> Nat {
  return match t { <| n = x |> => x | <| b = y |> => x }
}'
check variant-match-conflict ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'extend with #variants, #let-bindings; fn main(t : <| n : Nat, b : Bool |>) -> Bool {
  return let z = match t { <| n = v |> => v | <| b = v |> => v } in false
}'
check variant-match-expected ok 'extend with #variants; fn main(t : <| n : Nat, b : Bool |>) -> <| result : Bool |> {
  return match t { <| n = x |> => <| result = Nat::iszero(x) |> | <| b = x |> => <| result = x |> }
}'
check variant-pattern-for-sum ERROR_UNEXPECTED_PATTERN_FOR_TYPE 'extend with #sum-types, #variants;
fn main(t : Nat + Bool) -> Bool { return match t { <| n = x |> => missing } }'
check sum-pattern-for-variant ERROR_UNEXPECTED_PATTERN_FOR_TYPE 'extend with #sum-types, #variants;
fn main(t : <| n : Nat |>) -> Bool { return match t { inl(x) => missing } }'

check empty-match ERROR_ILLEGAL_EMPTY_MATCHING 'extend with #sum-types; fn main(s : Nat + Bool) -> Nat { return match s {} }'
check missing-inr ERROR_NONEXHAUSTIVE_MATCH_PATTERNS 'extend with #sum-types;
fn main(s : Nat + Bool) -> Nat { return match s { inl(x) => x | inl(y) => y } }'
check missing-inl ERROR_NONEXHAUSTIVE_MATCH_PATTERNS 'extend with #sum-types;
fn main(s : Nat + Bool) -> Bool { return match s { inr(b) => b } }'
check missing-variant ERROR_NONEXHAUSTIVE_MATCH_PATTERNS 'extend with #variants;
fn main(t : <| a : Nat, b : Bool |>) -> Nat { return match t { <| a = n |> => n | <| a = m |> => m } }'
check one-variant-all ok 'extend with #variants; fn main(t : <| only : Nat |>) -> Nat {
  return match t { <| only = n |> => n }
}'
check catch-all-sum ok 'extend with #sum-types; fn main(s : Nat + Bool) -> Nat + Bool {
  return match s { inl(x) => inl(x) | whole => whole }
}'
check catch-all-variant ok 'extend with #variants; fn main(t : <| n : Nat, b : Bool |>) -> <| b : Bool, n : Nat |> {
  return match t { whole => whole }
}'
check check-later-branch ERROR_UNDEFINED_VARIABLE 'extend with #sum-types;
fn main(s : Nat + Bool) -> Nat { return match s { whole => 0 | inr(b) => missing } }'
check nested-match ok 'extend with #sum-types, #variants;
fn main(s : Nat + <| a : Nat, b : Bool |>) -> Nat {
  return match s { inl(n) => n | inr(t) => match t { <| a = n |> => n | <| b = x |> => if x then 0 else 0 } }
}'
