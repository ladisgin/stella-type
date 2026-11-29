#!/bin/sh
set -eu
. ./tests/check.sh

check sequence ok 'extend with #sequencing, #unit-type; fn main(x : Nat) -> Nat { return unit; x }'
check sequence-first ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'extend with #sequencing, #unit-type; fn main(x : Nat) -> Unit { return 0; unit }'
check sequence-context ok 'extend with #sequencing, #unit-type, #lists; fn main(x : Nat) -> [Nat] { return unit; [] }'
check sequence-disabled 'sequence requires the #sequencing extension' 'fn main(x : Nat) -> Nat { return x; x }'

check deref-new ok 'extend with #references; fn main(n : Nat) -> Nat { return *new(0) }'
check new-context ok 'extend with #references, #lists; fn main(n : Nat) -> &[Nat] { return new([]) }'
check nested-ref ok 'extend with #references; fn main(r : &Nat) -> &Nat { return *new(r) }'
check deref-number ERROR_NOT_A_REFERENCE 'extend with #references; fn main(n : Nat) -> Nat { return *n }'
check ref-mismatch ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'extend with #references; fn main(r : &Nat) -> &Bool { return r }'
check ref-disabled 'reference type requires the #references extension' 'fn main(r : &Nat) -> Nat { return 0 }'

check assign ok 'extend with #references, #unit-type; fn main(r : &Nat) -> Unit { return r := 0 }'
check assign-wrong ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'extend with #references, #unit-type; fn main(r : &Nat) -> Unit { return r := false }'
check assign-left ERROR_NOT_A_REFERENCE 'extend with #references; fn main(n : Nat) -> Nat { return n := missing }'
check assign-result ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'extend with #references; fn main(r : &Nat) -> Nat { return r := 0 }'

check address ok 'extend with #references; fn main(n : Nat) -> &Nat { return <0xAf> }'
check address-ambiguous ERROR_AMBIGUOUS_REFERENCE_TYPE 'extend with #references; fn main(n : Nat) -> Nat { return *<0x0> }'
check address-wrong ERROR_UNEXPECTED_MEMORY_ADDRESS 'extend with #references; fn main(n : Nat) -> Nat { return <0x42> }'
check address-disabled 'memory address requires the #references extension' 'fn main(n : Nat) -> Nat { return <0x0> }'

check panic-ok ok 'extend with #panic; fn main(n : Nat) -> Bool { return panic! }'
check panic-no-context ERROR_AMBIGUOUS_PANIC_TYPE 'extend with #panic, #let-bindings; fn main(n : Nat) -> Nat { return let x = panic! in n }'
check panic-disabled 'panic! requires the #panic extension' 'fn main(n : Nat) -> Nat { return panic! }'

check exception-declaration ok 'extend with #exceptions, #exception-type-declaration; exception type = Nat fn main(n : Nat) -> Nat { return n }'
check exception-annotation ok 'extend with #exceptions, #exception-type-annotation; exception type = Bool fn main(n : Nat) -> Nat { return n }'
check exception-decl-off 'exception declaration requires the #exception-type-declaration extension' 'extend with #exceptions; exception type = Nat fn main(n : Nat) -> Nat { return n }'
check exception-decl-duplicate 'duplicate exception type declaration' 'extend with #exceptions, #exception-type-declaration; exception type = Nat exception type = Bool fn main(n : Nat) -> Nat { return n }'
check exception-decl-type 'list type requires the #lists extension' 'extend with #exceptions, #exception-type-declaration; exception type = [Nat] fn main(n : Nat) -> Nat { return n }'

check exception-source-order ERROR_UNDEFINED_VARIABLE 'extend with #exceptions, #exception-type-declaration, #records; fn main(n : Nat) -> Nat { return missing } exception type = {a : Nat, a : Bool}'

check throw-forward ok 'extend with #exceptions, #exception-type-declaration; fn main(n : Nat) -> Bool { return throw(n) } exception type = Nat'
check throw-wrong ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'extend with #exceptions, #exception-type-declaration; exception type = Bool fn main(n : Nat) -> Nat { return throw(n) }'
check throw-no-type ERROR_EXCEPTION_TYPE_NOT_DECLARED 'extend with #exceptions; fn main(n : Nat) -> Nat { return throw(missing) }'
check throw-ambiguous ERROR_AMBIGUOUS_THROW_TYPE 'extend with #exceptions, #exception-type-declaration, #let-bindings; exception type = Nat fn main(n : Nat) -> Nat { return let x = throw(n) in n }'
check throw-payload-first ERROR_UNDEFINED_VARIABLE 'extend with #exceptions, #exception-type-declaration, #let-bindings; exception type = Nat fn main(n : Nat) -> Nat { return let x = throw(missing) in n }'

check try-with ok 'extend with #exceptions, #exception-type-declaration; exception type = Nat fn main(n : Nat) -> Bool { return try { throw(n) } with { true } }'
check try-with-infer ok 'extend with #exceptions, #exception-type-declaration, #let-bindings; exception type = Nat fn main(n : Nat) -> Bool { return let x = try { true } with { false } in x }'
check try-with-mismatch ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'extend with #exceptions, #exception-type-declaration; exception type = Nat fn main(n : Nat) -> Nat { return try { n } with { false } }'
check try-with-first ERROR_UNDEFINED_VARIABLE 'extend with #exceptions, #exception-type-declaration; exception type = Nat fn main(n : Nat) -> Nat { return try { missing } with { false } }'
check try-with-undeclared ERROR_EXCEPTION_TYPE_NOT_DECLARED 'extend with #exceptions; fn main(n : Nat) -> Nat { return try { n } with { n } }'

check catch-payload ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'extend with #exceptions, #exception-type-declaration; exception type = Nat fn main(n : Nat) -> Bool { return try { true } catch { a => a } }'
check catch-local ERROR_UNDEFINED_VARIABLE 'extend with #exceptions, #exception-type-declaration; exception type = Nat fn main(n : Nat) -> Nat { return try { a } catch { a => a } }'
check catch-pattern ERROR_UNEXPECTED_PATTERN_FOR_TYPE 'extend with #exceptions, #exception-type-declaration, #structural-patterns; exception type = Bool fn main(n : Nat) -> Nat { return try { n } catch { succ(a) => a } }'
check catch-shadow ok 'extend with #exceptions, #exception-type-declaration; exception type = Bool fn main(n : Nat) -> Nat { return try { n } catch { n => if n then 0 else 0 } }'

check top ok 'extend with #top-type, #structural-subtyping; fn main(n : Nat) -> Top { return n }'
check bottom ok 'extend with #bottom-type, #structural-subtyping; fn main(x : Bot) -> Nat { return x }'
check reverse-top ERROR_UNEXPECTED_SUBTYPE 'extend with #top-type, #structural-subtyping; fn main(x : Top) -> Nat { return x }'
check subtype-gate ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'extend with #top-type; fn main(x : Nat) -> Top { return x }'
check top-disabled 'Top requires the #top-type extension' 'extend with #structural-subtyping; fn main(x : Nat) -> Top { return x }'
check bot-disabled 'Bot requires the #bottom-type extension' 'extend with #structural-subtyping; fn main(x : Bot) -> Nat { return x }'

check top-pair ok 'extend with #pairs, #top-type, #structural-subtyping; fn main(n : Nat) -> Top { return {n,n} }'
check top-empty-list ERROR_AMBIGUOUS_LIST 'extend with #lists, #top-type, #structural-subtyping; fn main(n : Nat) -> Top { return [] }'
check top-branches ok 'extend with #panic, #top-type, #structural-subtyping; fn main(b : Bool) -> Top { return if b then panic! else 0 }'
check top-lambda ok 'extend with #top-type, #structural-subtyping; fn main(n : Nat) -> Top { return fn(x : Nat) { return x } }'

check record-width ok 'extend with #records, #structural-subtyping; fn take(x : {a : Nat}) -> Nat { return x.a } fn main(n : Nat) -> Nat { return take({b = false, a = n}) }'
check record-gate ERROR_UNEXPECTED_RECORD_FIELDS 'extend with #records; fn main(n : Nat) -> {a : Nat} { return {b = false, a = n} }'
check record-depth ok 'extend with #records, #structural-subtyping, #top-type; fn main(r : {a : {b : Nat, c : Bool}}) -> {a : {b : Top}} { return r }'
check record-depth-wrong ERROR_UNEXPECTED_SUBTYPE 'extend with #records, #structural-subtyping; fn main(r : {a : {b : Bool}}) -> {a : {b : Nat}} { return r }'
check record-extra-checked ERROR_UNDEFINED_VARIABLE 'extend with #records, #structural-subtyping; fn main(n : Nat) -> {a : Nat} { return {a = n, b = missing} }'

check subtype-variant ok 'extend with #variants, #structural-subtyping, #top-type; fn main(v : <| a : Nat |>) -> <| b : Bool, a : Top |> { return v }'
check subtype-variant-wide ERROR_UNEXPECTED_SUBTYPE 'extend with #variants, #structural-subtyping; fn main(v : <| a : Nat, b : Bool |>) -> <| a : Nat |> { return v }'
check subtype-variant-payload ERROR_UNEXPECTED_SUBTYPE 'extend with #variants, #structural-subtyping; fn main(v : <| a : Nat |>) -> <| a : Bool |> { return v }'
check subtype-variant-shape ERROR_UNEXPECTED_SUBTYPE 'extend with #variants, #structural-subtyping, #nullary-variant-labels, #unit-type; fn main(v : <| a |>) -> <| a : Unit |> { return v }'

check subtype-pair ok 'extend with #pairs, #top-type, #structural-subtyping; fn main(p : {Nat, Bool}) -> {Top, Bool} { return p }'
check subtype-pair-reverse ERROR_UNEXPECTED_SUBTYPE 'extend with #pairs, #top-type, #structural-subtyping; fn main(p : {Top, Bool}) -> {Nat, Bool} { return p }'
check subtype-tuple ok 'extend with #tuples, #top-type, #structural-subtyping; fn main(p : {Nat, Nat, Nat}) -> {Nat, Top, Nat} { return p }'
check subtype-tuple-reverse ERROR_UNEXPECTED_SUBTYPE 'extend with #tuples, #top-type, #structural-subtyping; fn main(p : {Nat, Top, Nat}) -> {Nat, Nat, Nat} { return p }'
check subtype-tuple-length ERROR_UNEXPECTED_SUBTYPE 'extend with #tuples, #structural-subtyping; fn main(p : {Nat, Nat, Nat}) -> {Nat, Nat} { return p }'
check subtype-sum ok 'extend with #sum-types, #top-type, #structural-subtyping; fn main(s : Nat + Bool) -> Top + Top { return s }'
check subtype-sum-reverse ERROR_UNEXPECTED_SUBTYPE 'extend with #sum-types, #top-type, #structural-subtyping; fn main(s : Nat + Top) -> Nat + Bool { return s }'
check subtype-list ok 'extend with #lists, #top-type, #structural-subtyping; fn main(xs : [Nat]) -> [Top] { return xs }'
check subtype-list-reverse ERROR_UNEXPECTED_SUBTYPE 'extend with #lists, #top-type, #structural-subtyping; fn main(xs : [Top]) -> [Nat] { return xs }'

check subtype-function ok 'extend with #structural-subtyping, #top-type; fn main(f : fn(Top) -> Nat) -> fn(Nat) -> Top { return f }'
check subtype-function-param ERROR_UNEXPECTED_SUBTYPE 'extend with #structural-subtyping, #top-type; fn main(f : fn(Nat) -> Nat) -> fn(Top) -> Nat { return f }'
check subtype-function-result ERROR_UNEXPECTED_SUBTYPE 'extend with #structural-subtyping, #top-type; fn main(f : fn(Top) -> Top) -> fn(Nat) -> Nat { return f }'
check subtype-lambda ok 'extend with #structural-subtyping, #top-type; fn main(n : Nat) -> fn(Nat) -> Top { return fn(x : Top) { return n } }'
check subtype-lambda-param ERROR_UNEXPECTED_TYPE_FOR_PARAMETER 'extend with #structural-subtyping, #top-type; fn main(n : Nat) -> fn(Top) -> Nat { return fn(x : Nat) { return missing } }'
check subtype-function-arity ERROR_UNEXPECTED_SUBTYPE 'extend with #structural-subtyping, #multiparameter-functions; fn main(f : fn(Bool, Nat) -> Nat) -> fn(Nat) -> Nat { return f }'

check invariant-ref ok 'extend with #references, #structural-subtyping; fn main(r : &Nat) -> &Nat { return r }'
check invariant-ref-up ERROR_UNEXPECTED_SUBTYPE 'extend with #references, #structural-subtyping, #top-type; fn main(r : &Nat) -> &Top { return r }'
check invariant-ref-down ERROR_UNEXPECTED_SUBTYPE 'extend with #references, #structural-subtyping, #top-type; fn main(r : &Top) -> &Nat { return r }'
check invariant-record-ref ERROR_UNEXPECTED_SUBTYPE 'extend with #references, #records, #structural-subtyping; fn main(r : &{a : Nat, b : Bool}) -> &{a : Nat} { return r }'
check ref-write-subtype ok 'extend with #references, #structural-subtyping, #top-type, #unit-type; fn main(r : &Top) -> Unit { return r := 0 }'
check ref-write-pdf ERROR_UNEXPECTED_SUBTYPE 'extend with #references, #structural-subtyping, #top-type, #unit-type, #type-ascriptions; fn main(r : &Nat) -> Unit { return r := (0 as Top) }'

check subtype-base ERROR_UNEXPECTED_SUBTYPE 'extend with #structural-subtyping; fn main(n : Nat) -> Bool { return n }'
check subtype-field-priority ERROR_UNEXPECTED_FIELD_ACCESS 'extend with #structural-subtyping, #records; fn main(r : {x : Nat}) -> Bool { return r.y }'
check subtype-try-safe ERROR_UNEXPECTED_SUBTYPE 'extend with #exceptions, #exception-type-declaration, #let-bindings, #top-type, #structural-subtyping; exception type = Nat fn main(x : Top) -> Nat { return let y = try { x } with { 0 } in succ(y) }'
check bottom-functions ok 'extend with #bottom-type, #structural-subtyping; fn main(b : Bot) -> Nat { return b(0) }'
check bottom-argument ERROR_UNDEFINED_VARIABLE 'extend with #bottom-type, #structural-subtyping; fn main(b : Bot) -> Nat { return b(missing) }'
check bottom-projection ok 'extend with #bottom-type, #records, #structural-subtyping; fn main(b : Bot) -> Nat { return b.x }'
check bottom-deref ok 'extend with #bottom-type, #references, #structural-subtyping; fn main(b : Bot) -> Nat { return *b }'
check bottom-list ok 'extend with #bottom-type, #lists, #structural-subtyping; fn main(b : Bot) -> Nat { return List::head(b) }'
check fix-subtype ok 'extend with #structural-subtyping, #top-type, #fixpoint-combinator; fn main(f : fn(Top) -> Nat) -> Nat { return fix(f) }'

check join-inferred ok 'extend with #let-bindings, #structural-subtyping, #top-type; fn main(x : Top) -> Top { return let y = if true then 0 else x in y }'
check join-record ok 'extend with #let-bindings, #structural-subtyping, #records; fn main(n : Nat) -> Nat { return let r = if true then {a = n, b = n} else {a = n, c = n} in r.a }'
check join-match ok 'extend with #let-bindings, #structural-patterns, #structural-subtyping, #top-type; fn main(x : Top) -> Top { return let y = match true { true => 0 | false => x } in y }'
check join-try ok 'extend with #let-bindings, #exceptions, #exception-type-declaration, #structural-subtyping, #top-type; exception type = Nat fn main(x : Top) -> Top { return let y = try { 0 } with { x } in y }'
check join-keep-context ok 'extend with #let-bindings, #lists, #structural-subtyping; fn main(n : Nat) -> [Nat] { return let xs = if true then [n] else [] in xs }'
check bottom-pair ok 'extend with #bottom-type, #pairs, #structural-subtyping; fn main(b : Bot) -> Nat { return b.2 }'
check bottom-pair-range ERROR_TUPLE_INDEX_OUT_OF_BOUNDS 'extend with #bottom-type, #pairs, #structural-subtyping; fn main(b : Bot) -> Nat { return b.3 }'

check cast-dup ok 'extend with #type-cast, #pairs, #top-type, #structural-subtyping;
fn dup(x : Top) -> {Top, Top} { return {x, x} }
fn main(n : Nat) -> Nat { return (dup(n) cast as {Nat, Nat}).1 }'
check cast-operand ERROR_UNDEFINED_VARIABLE 'extend with #type-cast; fn main(n : Nat) -> Bool { return missing cast as Bool }'
check cast-target ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'extend with #type-cast; fn main(n : Nat) -> Nat { return n cast as Bool }'
check cast-dynamic ok 'extend with #type-cast; fn main(n : Nat) -> Bool { return n cast as Bool }'
check cast-disabled 'cast as requires the #type-cast extension' 'fn main(n : Nat) -> Nat { return n cast as Nat }'

check ambiguous-sum-pdf ok 'extend with #ambiguous-type-as-bottom, #sum-types, #structural-subtyping; fn main(n : Nat) -> Bool + Nat { return (fn(x : Nat) { return inr(x) })(n) }'
check ambiguous-sum-no-flag ERROR_AMBIGUOUS_SUM_TYPE 'extend with #sum-types, #structural-subtyping; fn main(n : Nat) -> Bool + Nat { return (fn(x : Nat) { return inr(x) })(n) }'
check ambiguous-left ok 'extend with #ambiguous-type-as-bottom, #sum-types, #let-bindings, #bottom-type; fn main(n : Nat) -> Nat + Bot { return let x = inl(n) in x }'
check ambiguous-sum-exact ok 'extend with #ambiguous-type-as-bottom, #sum-types, #let-bindings, #bottom-type; fn main(n : Nat) -> Bot + Nat { return let x = inr(n) in x }'
check ambiguous-payload ERROR_UNDEFINED_VARIABLE 'extend with #ambiguous-type-as-bottom, #sum-types, #let-bindings; fn main(n : Nat) -> Nat { return let x = inr(missing) in n }'

empty_list='fn main(n : Nat) -> [Bot] { return let xs = [] in xs }'
check bottom-list-literal ok "extend with #lists, #let-bindings, #bottom-type, #ambiguous-type-as-bottom; $empty_list"
check ambiguous-list-off ERROR_AMBIGUOUS_LIST "extend with #lists, #let-bindings, #bottom-type; $empty_list"
check bottom-panic ok 'extend with #panic, #let-bindings, #bottom-type, #ambiguous-type-as-bottom; fn main(n : Nat) -> Bot { return let x = panic! in x }'
check bottom-throw ok 'extend with #exceptions, #exception-type-declaration, #let-bindings, #bottom-type, #ambiguous-type-as-bottom; exception type = Nat fn main(n : Nat) -> Bot { return let x = throw(n) in x }'
check bottom-throw-bad ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'extend with #exceptions, #exception-type-declaration, #let-bindings, #ambiguous-type-as-bottom; exception type = Nat fn main(n : Nat) -> Nat { return let x = throw(false) in n }'
check bottom-address ok 'extend with #references, #let-bindings, #bottom-type, #ambiguous-type-as-bottom; fn main(n : Nat) -> &Bot { return let r = <0xff> in r }'
check bottom-address-wrong ERROR_UNEXPECTED_MEMORY_ADDRESS 'extend with #references, #ambiguous-type-as-bottom; fn main(n : Nat) -> Nat { return <0xff> }'
variant='fn main(n : Nat) -> <| n : Nat |> { return let v = <| n = n |> in v }'
check inferred-variant ok "extend with #variants, #let-bindings, #ambiguous-type-as-bottom; $variant"
check inferred-variant-off ERROR_AMBIGUOUS_VARIANT_TYPE "extend with #variants, #let-bindings; $variant"
check inferred-nullary ok 'extend with #variants, #let-bindings, #ambiguous-type-as-bottom, #nullary-variant-labels; fn main(n : Nat) -> <| a |> { return let v = <| a |> in v }'
check inferred-variant-bad ERROR_UNDEFINED_VARIABLE 'extend with #variants, #let-bindings, #ambiguous-type-as-bottom; fn main(n : Nat) -> Nat { return let v = <| n = missing |> in n }'

check bottom-cons ok 'extend with #lists, #panic, #let-bindings, #ambiguous-type-as-bottom, #structural-subtyping; fn main(n : Nat) -> [Nat] { return let xs = cons(panic!, [n]) in xs }'
check bottom-address-top ok 'extend with #references, #structural-subtyping, #top-type, #ambiguous-type-as-bottom; fn main(n : Nat) -> Top { return <0xff> }'

check stage2-priority-address ERROR_UNEXPECTED_MEMORY_ADDRESS 'extend with #references, #structural-subtyping; fn main(n : Nat) -> Bool { return <0x10> }'
check stage2-priority-assign ERROR_NOT_A_REFERENCE 'extend with #references, #structural-subtyping; fn main(n : Nat) -> Bool { return n := missing }'
check stage2-priority-projection ERROR_UNEXPECTED_FIELD_ACCESS 'extend with #records, #structural-subtyping; fn main(r : {a : Nat}) -> Nat { return succ(r.b) }'

check open-exceptions ok 'extend with #exceptions, #open-variant-exceptions;
exception variant index : Nat
fn fail(n : Nat) -> Bool { return throw(<| flag = false |>) }
exception variant flag : Bool
fn main(n : Nat) -> Bool { return try { try { fail(n) } catch { <| flag = b |> => if b then true else throw(<| index = n |>) } } catch { <| index = i |> => Nat::iszero(i) } }'
check open-unknown ERROR_UNEXPECTED_VARIANT_LABEL 'extend with #exceptions, #open-variant-exceptions; exception variant a : Nat fn main(n : Nat) -> Bool { return throw(<| b = n |>) }'
check open-payload ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'extend with #exceptions, #open-variant-exceptions; exception variant a : Nat fn main(n : Nat) -> Bool { return throw(<| a = false |>) }'
check open-duplicate ERROR_DUPLICATE_VARIANT_TYPE_FIELDS 'extend with #exceptions, #open-variant-exceptions; exception variant a : Nat exception variant a : Bool fn main(n : Nat) -> Nat { return n }'
check open-disabled 'exception variant declaration requires the #open-variant-exceptions extension' 'extend with #exceptions; exception variant a : Nat fn main(n : Nat) -> Nat { return n }'
check open-mixed 'cannot mix open and closed exception declarations' 'extend with #exceptions, #open-variant-exceptions, #exception-type-declaration; exception variant a : Nat exception type = Bool fn main(n : Nat) -> Nat { return n }'

check try-cast ok 'extend with #try-cast-as, #top-type; fn main(x : Top) -> Nat { return try { x } cast as Nat { n => succ(n) } with { 0 } }'
check try-cast-shadow ok 'extend with #try-cast-as; fn main(x : Bool) -> Nat { return try { x } cast as Nat { x => succ(x) } with { if x then 0 else 0 } }'
check try-cast-private ERROR_UNDEFINED_VARIABLE 'extend with #try-cast-as; fn main(x : Nat) -> Nat { return try { x } cast as Nat { y => y } with { y } }'
check try-cast-pattern ERROR_UNEXPECTED_PATTERN_FOR_TYPE 'extend with #try-cast-as, #structural-patterns; fn main(n : Nat) -> Nat { return try { n } cast as Bool { succ(x) => x } with { 0 } }'
check try-cast-result ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION 'extend with #try-cast-as; fn main(n : Nat) -> Nat { return try { n } cast as Bool { b => n } with { false } }'
check try-cast-operand ERROR_UNDEFINED_VARIABLE 'extend with #try-cast-as; fn main(n : Nat) -> Nat { return try { missing } cast as Bool { b => n } with { false } }'
check try-cast-disabled 'try cast as requires the #try-cast-as extension' 'fn main(n : Nat) -> Nat { return try { n } cast as Nat { x => x } with { 0 } }'

check cast-pattern ok 'extend with #type-cast-patterns, #top-type; fn main(x : Top) -> Nat { return match x { n cast as Nat => succ(n) | any => 0 } }'
check cast-pattern-total ok 'extend with #type-cast-patterns, #top-type, #structural-subtyping; fn main(n : Nat) -> Top { return match n { x cast as Top => x } }'
check cast-pattern-partial ERROR_NONEXHAUSTIVE_MATCH_PATTERNS 'extend with #type-cast-patterns, #top-type, #structural-subtyping; fn main(x : Top) -> Nat { return match x { n cast as Nat => n } }'
check cast-pattern-inner ERROR_UNEXPECTED_PATTERN_FOR_TYPE 'extend with #type-cast-patterns, #structural-patterns; fn main(n : Nat) -> Nat { return match n { succ(x) cast as Bool => missing | y => y } }'
check cast-pattern-variant-partition ok 'extend with #variants, #type-cast-patterns, #structural-subtyping; fn main(v : <| a : Nat, b : Bool |>) -> Bool { return match v { x cast as <| a : Nat |> => true | y cast as <| b : Bool |> => false } }'
check cast-pattern-record ok 'extend with #records, #type-cast-patterns, #structural-patterns, #structural-subtyping; fn main(r : {a : Nat, z : Bool}) -> Nat { return match r { {z = true} cast as {z : Bool} => 0 | {a = x, z = false} => x } }'
check cast-pattern-let ok 'extend with #let-bindings, #type-cast-patterns; fn main(n : Nat) -> Nat { return let x cast as Nat = n in x }'
check cast-pattern-disabled 'cast pattern requires the #type-cast-patterns extension' 'extend with #structural-patterns; fn main(n : Nat) -> Nat { return match n { x cast as Nat => x } }'

check cast-pattern-chain ok 'extend with #type-cast-patterns, #top-type, #structural-subtyping; fn main(n : Nat) -> Nat { return match n { (x cast as Nat) cast as Top => x } }'
check cast-pattern-field-chain ok 'extend with #records, #structural-patterns, #type-cast-patterns, #top-type, #structural-subtyping; fn main(r : {n : Nat}) -> Nat { return match r { {n = x cast as Nat} cast as {n : Top} => x } }'
check cast-pattern-chain-guard ERROR_NONEXHAUSTIVE_MATCH_PATTERNS 'extend with #type-cast-patterns, #variants, #structural-subtyping; fn main(v : <| a : Nat, b : Bool |>) -> Nat { return match v { (x cast as <| a : Nat, b : Bool |>) cast as <| a : Nat |> => 0 } }'

check cast-list-length-partition ok 'extend with #type-cast-patterns, #structural-patterns, #lists, #variants, #structural-subtyping;
fn main(xs : [<| a : Nat, b : Bool |>]) -> Nat { return match xs { v cast as [<| a : Nat |>] => 0 | [<| b = x |>] => 0 | cons(h,cons(j,t)) => 0 } }'
check cast-list-mixed-hole ERROR_NONEXHAUSTIVE_MATCH_PATTERNS 'extend with #type-cast-patterns, #lists, #variants, #structural-subtyping;
fn main(xs : [<| a : Nat, b : Bool |>]) -> Nat { return match xs { v cast as [<| a : Nat |>] => 0 | w cast as [<| b : Bool |>] => 0 } }'
