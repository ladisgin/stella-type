#!/bin/sh
set -eu

. ./tests/check.sh

for input in examples/identity.stella examples/increment-twice.stella examples/inc-ref.stella examples/fail-catch.stella examples/self-app.stella examples/reconstruct-nat.stella tests/extensions.stella; do
  check_program "$input" ok < "$input"
done

check_program syntax-error failure < tests/syntax-error.stella
grep -iq 'syntax error' "$tmp/err"

check_program unterminated-comment failure < tests/unterminated-comment.stella
grep -q 'unterminated block comment' "$tmp/err"

check_program missing-main ERROR_MISSING_MAIN < tests/missing-main.stella

check_program increment-twice-error ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION < tests/increment-twice-error.stella
tr '\n' ' ' < "$tmp/err" | grep -Eq 'expected[[:space:]]+Nat([[:space:][:punct:]]+)got[[:space:]]+Bool([[:space:][:punct:]]|$)'

check_program reconstruction-call-error ERROR_UNEXPECTED_TYPE_FOR_EXPRESSION < tests/reconstruction-call-error.stella
grep -Eq 'expected fn\(.*\) -> .* with actual Nat for expression f([[:space:]]|$)' "$tmp/err"
