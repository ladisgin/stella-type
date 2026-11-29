#!/bin/sh
set -eu
. ./tests/check.sh

check unit ok 'extend with #unit-type; fn main(n : Nat) -> Unit { return unit }'
check unit-mismatch ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'extend with #unit-type; fn main(n : Nat) -> Nat { return unit }'
check unit-syntax-disabled 'Unit requires the #unit-type extension' 'fn main(f : fn(Unit) -> Bool) -> Nat { return 0 }'
check unit-value-disabled 'unit requires the #unit-type extension' 'fn main(n : Nat) -> Nat { return unit }'

check let-use ok 'extend with #let-bindings; fn main(n : Nat) -> Bool { return let b = Nat::iszero(n) in b }'
check let-shadow ok 'extend with #let-bindings; fn main(n : Nat) -> Nat { return let x = n in if (let x = true in x) then x else n }'
check let-outer-rhs ok 'extend with #let-bindings; fn main(x : Nat) -> Nat { return let x = succ(x) in x }'
check let-no-self ERROR_UNDEFINED_VARIABLE 'extend with #let-bindings; fn main(n : Nat) -> Nat { return let x = x in n }'
check let-body-expected ERROR_UNEXPECTED_LAMBDA 'extend with #let-bindings; fn main(n : Nat) -> Nat { return let x = n in fn(b : Bool) { return absent } }'
check let-disabled 'let requires the #let-bindings extension' 'fn main(x : Nat) -> Nat { return let y = x in y }'

check as-nat ok 'extend with #type-ascriptions; fn main(n : Nat) -> Nat { return 0 as Nat }'
check as-bool ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'extend with #type-ascriptions; fn main(n : Nat) -> Bool { return 0 as Bool }'
check as-outer-error ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'extend with #type-ascriptions; fn main(n : Nat) -> Bool { return 0 as Nat }'
check as-inner-first ERROR_UNEXPECTED_LAMBDA 'extend with #type-ascriptions; fn main(n : Nat) -> Bool { return (fn(x : Nat) { return absent }) as Nat }'
check as-disabled 'as requires the #type-ascriptions extension' 'fn main(n : Nat) -> Nat { return 0 as Nat }'

check tuple-empty ok 'extend with #tuples; fn main(n : Nat) -> {} { return {} }'
check tuple-pair ok 'extend with #pairs; fn main(n : Nat) -> {Nat, Bool} { return {n, true} }'
check tuple-triple ok 'extend with #tuples; fn main(n : Nat) -> {Nat, Bool, {Nat}} { return {n, true, {0}} }'
check tuple-inferred ok 'extend with #let-bindings, #tuples; fn main(n : Nat) -> {Bool, Nat} { return let pair = {false, n} in pair }'
check tuple-length ERROR_UNEXPECTED_TUPLE_LENGTH 'extend with #tuples; fn main(n : Nat) -> {Nat} { return {absent, n} }'
check tuple-shape ERROR_UNEXPECTED_TUPLE 'extend with #tuples; fn main(n : Nat) -> Nat { return {absent} }'
check tuple-component ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'extend with #pairs; fn main(n : Nat) -> {Nat, Bool} { return {false, n} }'
check tuple-arity-disabled 'tuple requires the #tuples extension' 'extend with #pairs; fn main(n : Nat) -> {Nat, Nat, Nat} { return {n, n, n} }'

check tuple-first ok 'extend with #pairs; fn main(p : {Bool, Nat}) -> Bool { return p.1 }'
check tuple-second ok 'extend with #pairs; fn main(p : {Bool, Nat}) -> Nat { return p.2 }'
check tuple-last ok 'extend with #tuples; fn main(n : Nat) -> Bool { return {n, n, true}.3 }'
check tuple-zero ERROR_TUPLE_INDEX_OUT_OF_BOUNDS 'extend with #pairs; fn main(p : {Nat, Bool}) -> Nat { return p.0 }'
check tuple-past-end ERROR_TUPLE_INDEX_OUT_OF_BOUNDS 'extend with #pairs; fn main(p : {Nat, Bool}) -> Nat { return p.3 }'
check tuple-empty-index ERROR_TUPLE_INDEX_OUT_OF_BOUNDS 'extend with #tuples; fn main(n : Nat) -> Nat { return {}.1 }'
check tuple-from-nat ERROR_NOT_A_TUPLE 'extend with #tuples; fn main(n : Nat) -> Nat { return n.1 }'
check tuple-project-disabled 'tuple projection requires the #tuples extension' 'fn main(n : Nat) -> Nat { return n.1 }'
check tuple-index-overflow ERROR_TUPLE_INDEX_OUT_OF_BOUNDS 'extend with #pairs; fn main(p : {Nat, Bool}) -> Nat { return p.4294967297 }'
check tuple-index-overflow-long ERROR_TUPLE_INDEX_OUT_OF_BOUNDS 'extend with #pairs; fn main(p : {Nat, Bool}) -> Nat { return p.999999999999999999999999 }'

check record-order ok 'extend with #records; fn main(n : Nat) -> {a : Nat, b : Bool} { return {b = true, a = n} }'
check record-infer ok 'extend with #records, #let-bindings; fn main(n : Nat) -> {a : {b : Nat}} { return let x = {a = {b = n}} in x }'
check record-empty ok 'extend with #records; fn main(n : Nat) -> {} { return {} }'
check record-type-duplicate ERROR_DUPLICATE_RECORD_TYPE_FIELDS 'extend with #records; fn main(x : {a : Nat, a : Bool}) -> Nat { return 0 }'
check record-value-duplicate ERROR_DUPLICATE_RECORD_FIELDS 'extend with #records; fn main(n : Nat) -> {a : Nat} { return {a = n, a = false} }'
check record-type-disabled 'record requires the #records extension' 'fn main(r : {a : Nat}) -> Nat { return 0 }'
check record-value-disabled 'record requires the #records extension' 'fn main(n : Nat) -> Nat { return {a = n} }'
check empty-both-default ERROR_TUPLE_INDEX_OUT_OF_BOUNDS 'extend with #records, #tuples; fn main(n : Nat) -> Nat { return {}.1 }'

check record-missing ERROR_MISSING_RECORD_FIELDS 'extend with #records; fn main(n : Nat) -> {a : Nat, b : Nat} { return {a = n} }'
check record-extra ERROR_UNEXPECTED_RECORD_FIELDS 'extend with #records; fn main(n : Nat) -> {a : Nat} { return {a = n, b = missing} }'
check record-wrong-shape ERROR_UNEXPECTED_RECORD 'extend with #records; fn main(n : Nat) -> Nat { return {a = missing} }'
check record-empty-missing ERROR_MISSING_RECORD_FIELDS 'extend with #records, #tuples; fn main(n : Nat) -> {a : Nat} { return {} }'
check record-empty-wrong-shape ERROR_UNEXPECTED_RECORD 'extend with #records; fn main(n : Nat) -> Nat { return {} }'
check record-field-type ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'extend with #records; fn main(n : Nat) -> {a : Bool} { return {a = n} }'
check record-field-lambda ERROR_UNEXPECTED_LAMBDA 'extend with #records; fn main(n : Nat) -> {a : Bool} { return {a = fn(x : Nat) { return missing }} }'
check record-field-first ERROR_UNDEFINED_VARIABLE 'extend with #records; fn main(n : Nat) -> {a : Nat, b : Bool} { return {b = missing, a = false} }'

check record-select ok 'extend with #records; fn main(r : {n : Nat, b : Bool}) -> Bool { return r.b }'
check record-select-missing ERROR_UNEXPECTED_FIELD_ACCESS 'extend with #records; fn main(r : {n : Nat}) -> Bool { return r.b }'
check record-select-number ERROR_NOT_A_RECORD 'extend with #records; fn main(n : Nat) -> Nat { return n.b }'
check record-select-operand ERROR_UNDEFINED_VARIABLE 'extend with #records; fn main(n : Nat) -> Nat { return missing.b }'
check record-select-empty ERROR_UNEXPECTED_FIELD_ACCESS 'extend with #records; fn main(n : Nat) -> Nat { return {}.b }'
check record-select-disabled 'field access requires the #records extension' 'fn main(n : Nat) -> Nat { return n.b }'
check compose-products ok 'extend with #records, #let-bindings, #type-ascriptions, #tuples, #unit-type;
fn main(n : Nat) -> Nat {
  return let p = ({tag = unit, data = {n, true}} as {data : {Nat, Bool}, tag : Unit}) in
    if p.data.2 then p.data.1 else 0
}'
