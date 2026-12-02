#!/bin/bash

set -u
shopt -s nullglob

dir="$(cd "$(dirname "$0")" && pwd)"
asm="$dir/../../build/debug/i8080ade"

tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT

cyan='\033[1;36m'
green='\033[1;32m'
red='\033[1;31m'
blue='\033[1;34m'
pink='\033[1;35m'
reset='\033[0m'

pass=0
fail=0

fail_case() {
  echo -e "${red}FAIL${reset} $1: $2"
  fail=$((fail + 1))
}

pass_case() {
  echo -e "${green}PASS${reset} $1"
  pass=$((pass + 1))
}

check_diagnostics() {
  local src=$1 expected=$2 name=$3

  "$asm" --dump=diagnostics-raw "$src" >"$tmp/diags" 2>"$tmp/err" || {
    fail_case "$name" "diagnostics dump failed"
    sed 's/^/  /' "$tmp/err"
    return 1
  }

  if ! diff -wB "$expected" "$tmp/diags" >"$tmp/diff"; then
    fail_case "$name" "Produced diagnostics does not match expected ones."
    if grep -q '^<' "$tmp/diff"; then
      sed -n 's/^< /  - /p' "$tmp/diff"
    fi

    if grep -q '^>' "$tmp/diff"; then
      sed -n 's/^> /  + /p' "$tmp/diff"
    fi

    return 1
  fi

  return 0
}

echo -e "${blue}INTEGRATION TESTS\n-----------------\n${reset}"

if [ ! -x "$asm" ]; then
  echo "missing $asm (run 'make test' first)" >&2
  exit 1
fi

echo -e "${cyan}Valid programs${reset}"

for src in "$dir"/valid/*.asm; do
  name="valid/$(basename "$src" .asm)"
  expected="${src%.asm}.bin"
  out="$tmp/out.bin"

  [ -f "$expected" ] || {
    fail_case "$name" "missing ${expected#$dir/}"
    continue
  }

  "$asm" -a "$src" "$out" >"$tmp/out" 2>"$tmp/err" || {
    fail_case "$name" "assembly failed"
    sed 's/^/  /' "$tmp/out" "$tmp/err"
    continue
  }

  cmp -s "$expected" "$out" || {
    fail_case "$name" "output differs from ${expected#$dir/}"
    cmp "$expected" "$out" 2>&1 | sed 's/^/  /'
    continue
  }

  pass_case "$name"
done

echo -e "\n${pink}Invalid programs${reset}"

for src in "$dir"/invalid/*.asm; do
  name="invalid/$(basename "$src" .asm)"
  expected="${src%.asm}.diag"
  out="$tmp/out.bin"
  [ -f "$expected" ] || {
    fail_case "$name" "missing ${expected#$dir/}"
    continue
  }
  check_diagnostics "$src" "$expected" "$name" || continue

  pass_case "$name"
done

echo

echo -e "${green}$pass passed${reset}, ${red}$fail failed${reset}"

[ "$fail" -eq 0 ]
