# Vector FP class throughput: each class alone, the three pairs and the
# three-class mix.
TESTS := fadd fmul fmla add_mul fmla_add fmla_mul fmla_add_mul
TEST_SRC = $(APP_DIR)/$(1)/main.c

# The 48-op bodies use the throughput-suite default.  The 1536-op
# fmla_add_mul body uses a shorter trip count so both timed regions stay in
# the same cycle range.
ITERS ?= 100000
BIG_ITERS ?= 2000
ifeq ($(APP_NAME),fmla_add_mul)
APP_CPPFLAGS += -DBENCH_ITERS=$(BIG_ITERS)ULL
else
APP_CPPFLAGS += -DBENCH_ITERS=$(ITERS)ULL
endif
