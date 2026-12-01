# FMA dependence chains: accumulator, multiplicand-1 and multiplicand-2
# feedback, plus an independent-FMA throughput control.
TESTS := acc_chain mul1_chain mul2_chain indep16
TEST_SRC = $(APP_DIR)/$(1)/main.c

# One iteration is one chain body.  1000 outer iterations give 256K dependent
# FMAs for the 256-FMA bodies; ITERS=64 matches the original case's trip count.
ITERS ?= 1000
APP_CPPFLAGS += -DBENCH_ITERS=$(ITERS)ULL
