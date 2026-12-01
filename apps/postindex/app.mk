# Post-index vs explicit-address load throughput: one or four streams,
# scalar LDR and pair LDP.
TESTS := post1 explicit1 post4 explicit4 ldp_post4 postindex_split
TEST_SRC = $(APP_DIR)/$(1)/main.c

# 100000 iterations match the other load-throughput tests; the original case
# used 1024.
ITERS ?= 100000
APP_CPPFLAGS += -DBENCH_ITERS=$(ITERS)ULL
