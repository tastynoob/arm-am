# Integer dependence-chain tests.  Every body has a true data dependency;
# fully independent throughput tests belong in apps/throughput.
TESTS := madd_chain madd_mul
TEST_SRC = $(APP_DIR)/$(1)/main.c

# 1000 outer iterations give 256K dependent MADD for madd_chain and 1.536M
# multiply ops for madd_mul; ITERS=64 matches the original trip counts.
ITERS ?= 1000
APP_CPPFLAGS += -DBENCH_ITERS=$(ITERS)ULL
