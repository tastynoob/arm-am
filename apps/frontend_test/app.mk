# Ported from OpenXiangShan/nexus-am tests/frontendtest.
TESTS := 2fetch aluwidth brnum brnum2 brnum2_uftb brnum3 brsimple brwidth \
         fe_fb_supply fe_indirect_jump forloop fpuwidth ifuwidth ittage \
         ras_recursive rastest \
         renamewidth resolve tage1 tage2 tage3 tage4 tage5
TEST_SRC = $(APP_DIR)/$(1)/main.c

ifneq ($(filter fe_fb_supply fe_indirect_jump,$(APP_NAME)),)
APP_ASM_SOURCE := $(APP_DIR)/$(APP_NAME)/kernels.S
ifneq ($(strip $(ITERS)),)
APP_CPPFLAGS += -DTEST_ITERS=$(ITERS)
endif
endif
ifeq ($(APP_NAME),fe_indirect_jump)
ifneq ($(strip $(INDIRECT_PATTERN)),)
APP_CPPFLAGS += -DINDIRECT_PATTERN=pattern_$(INDIRECT_PATTERN)
endif
endif
