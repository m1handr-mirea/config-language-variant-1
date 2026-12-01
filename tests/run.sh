#!/bin/sh
set -eu

program=${1:-build/configc}
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' 0
source="$tmp/input.cfg"
output="$tmp/output.json"
errors="$tmp/errors.txt"
cases=0

expect_json() {
    label=$1
    expected=$2
    cat > "$source"
    "$program" --output "$output" --input "$source"
    printf '%s\n' "$expected" > "$tmp/expected.json"
    if ! diff -u "$tmp/expected.json" "$output"; then
        printf 'FAIL: %s\n' "$label" >&2
        exit 1
    fi
    cases=$((cases + 1))
}

expect_error() {
    label=$1
    location=$2
    message=$3
    cat > "$source"
    printf 'untouched\n' > "$output"
    status=0
    "$program" --input "$source" --output "$output" 2> "$errors" || status=$?
    if [ "$status" -ne 1 ] || ! grep -q -F "$source:$location: $message" "$errors" ||
       [ "$(cat "$output")" != untouched ]; then
        printf 'FAIL: %s (status %s)\n' "$label" "$status" >&2
        cat "$errors" >&2
        exit 1
    fi
    cases=$((cases + 1))
}

expect_json 'standalone number' '-0.25E+2' <<'CFG'
-.25E+2
CFG

expect_json 'all number forms and JSON normalization' '[0, -7, 0.125, -0.5, 1.0, 2.0e2, 3.25E-1, 4e+2]' <<'CFG'
{ 000. -0007. .125. -.5. 1.. 2.e2. 03.25E-1. 4e+2. }
CFG

expect_json 'trailing point outside arrays' '10.0' <<'CFG'
10.
CFG

expect_json 'comments, nested arrays, empty arrays and declarations' '[[[], [1, [2]]], -5]' <<'CFG'
# Однострочный комментарий
_base is -6;
data is { { }. { 1. { 2. }. }. }; # комментарий после объявления
%{
Игнорируются даже { } # !(missing).
%}
{ !(data). !(_base 1 +). }
CFG

expect_json 'postfix expressions, array operands and shadowed shorthand' '[[12, []], 2, -2, 3, 0.5, 6, 9]' <<'CFG'
base is 4;
mod is 9;
is is !(base 2 +);
{ !({ !(base base + base +). {}. }).
  !(8 3 mod()). !(-8 3 mod()). !(4 !(1 2 +) min).
  !(0.5 2 min()). !(is). !(mod). }
CFG

expect_json 'multiple top-level values' '[1, [2], 3]' <<'CFG'
1
{2.}
!(1 2 +)
CFG

expect_json 'declarations and comments only' '[]' <<'CFG'
unused is {};
# no output values
CFG

expect_json 'empty source' '[]' </dev/null

expect_error 'missing array delimiter' '1:8' 'syntax error' <<'CFG'
{ 1. 2 }
CFG

expect_error 'unclosed nested array' '2:1' 'syntax error' <<'CFG'
{ { 1. }.
CFG

expect_error 'missing declaration terminator' '2:1' 'syntax error' <<'CFG'
base is 1
CFG

expect_error 'incomplete postfix expression' '2:1' 'syntax error' <<'CFG'
!(1 2 +
CFG

expect_error 'empty postfix expression' '1:3' 'syntax error' <<'CFG'
!()
CFG

expect_error 'invalid name' '1:2' 'syntax error' <<'CFG'
a1 is 1;
CFG

expect_error 'unexpected character' '1:1' 'unexpected character' <<'CFG'
@
CFG

expect_error 'invalid exponent' '1:2' 'expected digits in the exponent' <<'CFG'
2e+
CFG

expect_error 'unterminated block comment' '2:3' 'unterminated block comment' <<'CFG'
# line one
  %{ unclosed
CFG

expect_error 'duplicate constant' '2:1' "duplicate constant 'a'" <<'CFG'
a is 1;
a is 2;
CFG

expect_error 'forward reference' '1:8' "unknown constant 'b'" <<'CFG'
a is !(b);
b is 3;
CFG

expect_error 'unknown postfix function' '1:7' "unknown function 'max'" <<'CFG'
!(1 2 max())
CFG

expect_error 'stack underflow' '1:5' 'expected two operands' <<'CFG'
!(1 +)
CFG

expect_error 'extra operands' '1:1' 'expression must leave exactly one value' <<'CFG'
!(1 2)
CFG

expect_error 'wrong operand type' '1:8' 'operation requires numeric operands' <<'CFG'
!({} 2 +)
CFG

expect_error 'remainder by zero' '1:7' 'modulo by zero' <<'CFG'
!(7 0 mod)
CFG

expect_error 'arithmetic out of range' '1:15' 'number is outside the arithmetic range' <<'CFG'
!(1e9999999 1 +)
CFG

status=0
"$program" --input "$source" 2>"$errors" || status=$?
[ "$status" -eq 2 ]
grep -q -F 'Usage:' "$errors"
cases=$((cases + 1))

"$program" --help >"$tmp/help.txt"
grep -q -F 'Usage:' "$tmp/help.txt"
cases=$((cases + 1))

status=0
"$program" --input "$tmp/missing.cfg" --output "$output" 2>"$errors" || status=$?
[ "$status" -eq 1 ]
grep -q -F "$tmp/missing.cfg: cannot open input file" "$errors"
cases=$((cases + 1))

printf '1\n' > "$source"
status=0
"$program" --input "$source" --output "$tmp" 2>"$errors" || status=$?
[ "$status" -eq 1 ]
grep -q -F "$tmp: cannot write output file" "$errors"
cases=$((cases + 1))

printf 'Passed %s tests.\n' "$cases"
