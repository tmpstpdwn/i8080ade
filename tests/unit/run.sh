#!/bin/bash

set -u
shopt -s nullglob

dir="$(cd "$(dirname "$0")" && pwd)"
test_dir="$dir/../../build/debug/tests/unit"

cyan='\033[1;36m'
red='\033[1;31m'
green='\033[1;32m'
blue='\033[1;34m'
reset='\033[0m'

pass=0
fail=0

echo -e "${blue}UNIT TESTS\n----------${reset}\n"

if [ ! -d "$test_dir" ]; then
  echo "missing $test_dir (run 'make test' first)" >&2
  exit 1
fi

for test in "$test_dir"/*; do
  [ -f "$test" ] && [ -x "$test" ] || continue

  name="$(basename "$test")"

  echo -e "${cyan}${name}${reset}"

  if "$test"; then
    echo -e "${green}PASS${reset}"
    pass=$((pass + 1))
  else
    echo -e "${red}FAIL${reset}"
    fail=$((fail + 1))
  fi
done

if [ $((pass + fail)) -eq 0 ]; then
  echo -e "${red}No unit tests found in $test_dir${reset}" >&2
  exit 1
fi

echo
echo -e "${green}$pass passed${reset}, ${red}$fail failed${reset}"

[ "$fail" -eq 0 ]
