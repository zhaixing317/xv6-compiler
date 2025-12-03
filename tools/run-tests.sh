#!/usr/bin/env bash
set -euo pipefail

# Run ccpl -> asm -> machine for every .m in ccpl/test
SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
ROOT=$(cd "$SCRIPT_DIR/.." && pwd)
cd "$ROOT"

start_time=$(date '+%Y-%m-%d %H:%M:%S')
echo "== TEST SUITE START: $start_time =="

FAILS=0
COUNT=0

for test_file in ccpl/test/*.m; do
  COUNT=$((COUNT+1))
  test_name=$(basename "$test_file" .m)
  printf "\n-- [%02d] Testing: %s --\n" "$COUNT" "$test_name"

  # run pipeline: ccpl -> asm -> machine
  ./ccpl/build/ccpl "$test_file" "$test_name.s" && \
    ./asm-machine/build/asm "$test_name.s" && \
    ./asm-machine/build/machine "$test_name.o"
  status=$?

  if [ $status -eq 0 ]; then
    printf "[PASS] %s\n" "$test_name"
  else
    printf "[FAIL] %s (status=%d)\n" "$test_name" "$status"
    FAILS=$((FAILS+1))
  fi

done

end_time=$(date '+%Y-%m-%d %H:%M:%S')
echo "\n== TEST SUITE END: $end_time =="
echo "Total: $COUNT, Passed: $((COUNT-FAILS)), Failed: $FAILS"

exit 0
