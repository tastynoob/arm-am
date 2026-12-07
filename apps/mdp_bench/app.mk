# 教学用 MDP minibench（4 个用例）。
TESTS := fixed_dist_raw phase_decay path_var_dist path_alt_same_st

TEST_SRC = $(APP_DIR)/$(1)/main.c

# 参数同时交给 C（-D）和汇编器（--defsym），汇编里可以直接写 #LEARN_ITERS。
ifeq ($(APP_NAME),fixed_dist_raw)
LEARN_ITERS ?= 4
APP_CPPFLAGS += -DLEARN_ITERS=$(LEARN_ITERS)
APP_CFLAGS += -Wa,--defsym,LEARN_ITERS=$(LEARN_ITERS)
endif
