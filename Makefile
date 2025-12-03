
# Number of seconds to wait for the `machine` to finish before killing it.
# Can be overridden when invoking make: `make TEST_TIMEOUT=10 test-all`
TEST_TIMEOUT ?= 5

# Directory to place all generated test artifacts and aggregated logs
TEST_DIR ?= test_results


all: subject/asm subject/machine ccpl/build/ccpl
	@echo "Running single test: ${test}"; \
	OUTDIR=$(TEST_DIR)/${test}; mkdir -p $$OUTDIR; \
	./ccpl/build/ccpl ccpl/test/${test}.m $$OUTDIR/${test}.s && \
	./subject/asm $$OUTDIR/${test}.s && \
	( if [ -f test_inputs/${test}.stdin ]; then \
		timeout ${TEST_TIMEOUT}s ./subject/machine $$OUTDIR/${test}.o < test_inputs/${test}.stdin > $$OUTDIR/run.log 2>&1; \
	else \
		timeout ${TEST_TIMEOUT}s ./subject/machine $$OUTDIR/${test}.o > $$OUTDIR/run.log 2>&1; \
	fi );


LOGFILE ?= $(TEST_DIR)/test-results.log

test-all: subject/asm subject/machine ccpl/build/ccpl
	@echo "Testing all files in ccpl/test directory..."; \
	mkdir -p $(TEST_DIR); \
	( \
	  PASS=0; TOTAL=0; \
	  for test_file in ccpl/test/*.m; do \
	    test_name=$$(basename $$test_file .m); \
	    OUTDIR=$(TEST_DIR)/$$test_name; mkdir -p $$OUTDIR; \
	    echo "\n========================================"; \
	    echo "Testing: $$test_name"; \
	    echo "========================================"; \
	    ./ccpl/build/ccpl $$test_file $$OUTDIR/$$test_name.s && ./subject/asm $$OUTDIR/$$test_name.s && \
	    ( if [ -f test_inputs/$$test_name.stdin ]; then \
	        timeout ${TEST_TIMEOUT}s ./subject/machine $$OUTDIR/$$test_name.o < test_inputs/$$test_name.stdin > $$OUTDIR/run.log 2>&1; \
	      else \
	        timeout ${TEST_TIMEOUT}s ./subject/machine $$OUTDIR/$$test_name.o > $$OUTDIR/run.log 2>&1; \
	      fi ); \
	    STATUS=$$?; \
	    TOTAL=$$((TOTAL+1)); \
	    if [ $$STATUS -eq 0 ]; then \
	      echo "✓ $$test_name passed"; PASS=$$((PASS+1)); \
	    else \
	      echo "✗ $$test_name failed (exit=$$STATUS)"; \
	    fi; \
	  done; \
	  echo "\n========================================"; \
	  echo "All tests completed"; \
	  echo "========================================"; \
	  printf "\n==== TEST SUMMARY ===\nTotal tests: %s\nPassed: %s\nFailed: %s\nTimestamp: %s\n" "$$TOTAL" "$$PASS" "$$((TOTAL-PASS))" "$$(date '+%Y-%m-%d %H:%M:%S')"; \
	) 2>&1 | tee $(LOGFILE)

clean:
	rm -rf *.s *.o $(TEST_DIR)