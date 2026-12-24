ifneq ($(filter default undefined,$(origin CXX)),)
CXX := /usr/bin/clang++
endif

CXXFLAGS ?= -std=gnu++26 -O1 -g -Wall -Wextra -Werror -Wno-unused-parameter -Wno-sign-compare -Wno-unused-variable -Wno-overloaded-virtual -Wno-comment \
            -fsanitize=address,undefined -fno-omit-frame-pointer \
            -Ishims -I../../include/

ifneq ($(findstring clang,$(CXX)),)
CXXFLAGS += -Wno-unused-private-field -Wno-macro-redefined
endif

REAL_GFXBASE := ../../src/gfxbase.cpp
REAL_GFXHEX  := ../../src/gfxhex.cpp
HAL_SRC      := host_hal.cpp

BIN := test_gfxbase test_effects test_effects_37x23 test_effects_480x320 test_patterns test_patterns_37x23 test_patterns_480x320 test_hex test_strip
DEPS := $(addsuffix .d,$(BIN))

.PHONY: all test clean

all: $(BIN)

test_gfxbase: test_gfxbase.cpp
	$(CXX) $(CXXFLAGS) -MMD -MP -MF $@.d $< -o $@

test_effects: test_effects.cpp
	$(CXX) $(CXXFLAGS) -MMD -MP -MF $@.d $< -o $@

test_effects_37x23: test_effects.cpp
	$(CXX) $(CXXFLAGS) -MMD -MP -MF $@.d -DMATRIX_WIDTH=37 -DMATRIX_HEIGHT=23 $< -o $@

test_effects_480x320: test_effects.cpp
	$(CXX) $(CXXFLAGS) -MMD -MP -MF $@.d -DMATRIX_WIDTH=480 -DMATRIX_HEIGHT=320 $< -o $@

test_patterns: test_patterns.cpp $(REAL_GFXBASE) $(HAL_SRC)
	$(CXX) $(CXXFLAGS) -DUSE_MATRIX=1 -DMATRIX_WIDTH=64 -DMATRIX_HEIGHT=64 -MM -MT $@ test_patterns.cpp $(REAL_GFXBASE) $(HAL_SRC) > $@.d
	$(CXX) $(CXXFLAGS) -DUSE_MATRIX=1 -DMATRIX_WIDTH=64 -DMATRIX_HEIGHT=64 test_patterns.cpp $(REAL_GFXBASE) $(HAL_SRC) -o $@

test_patterns_37x23: test_patterns.cpp $(REAL_GFXBASE) $(HAL_SRC)
	$(CXX) $(CXXFLAGS) -DUSE_MATRIX=1 -DMATRIX_WIDTH=37 -DMATRIX_HEIGHT=23 -MM -MT $@ test_patterns.cpp $(REAL_GFXBASE) $(HAL_SRC) > $@.d
	$(CXX) $(CXXFLAGS) -DUSE_MATRIX=1 -DMATRIX_WIDTH=37 -DMATRIX_HEIGHT=23 test_patterns.cpp $(REAL_GFXBASE) $(HAL_SRC) -o $@

test_patterns_480x320: test_patterns.cpp $(REAL_GFXBASE) $(HAL_SRC)
	$(CXX) $(CXXFLAGS) -DUSE_MATRIX=1 -DMATRIX_WIDTH=480 -DMATRIX_HEIGHT=320 -MM -MT $@ test_patterns.cpp $(REAL_GFXBASE) $(HAL_SRC) > $@.d
	$(CXX) $(CXXFLAGS) -DUSE_MATRIX=1 -DMATRIX_WIDTH=480 -DMATRIX_HEIGHT=320 test_patterns.cpp $(REAL_GFXBASE) $(HAL_SRC) -o $@

test_hex: test_hex.cpp $(REAL_GFXHEX) $(REAL_GFXBASE) $(HAL_SRC)
	$(CXX) $(CXXFLAGS) -DHEXAGON=1 -DHEX_RINGS=10 -MM -MT $@ test_hex.cpp $(REAL_GFXHEX) $(REAL_GFXBASE) $(HAL_SRC) > $@.d
	$(CXX) $(CXXFLAGS) -DHEXAGON=1 -DHEX_RINGS=10 test_hex.cpp $(REAL_GFXHEX) $(REAL_GFXBASE) $(HAL_SRC) -o $@

test_strip: test_strip.cpp $(REAL_GFXBASE) $(HAL_SRC)
	$(CXX) $(CXXFLAGS) -DMATRIX_WIDTH=144 -DMATRIX_HEIGHT=1 -MM -MT $@ test_strip.cpp $(REAL_GFXBASE) $(HAL_SRC) > $@.d
	$(CXX) $(CXXFLAGS) -DMATRIX_WIDTH=144 -DMATRIX_HEIGHT=1 test_strip.cpp $(REAL_GFXBASE) $(HAL_SRC) -o $@

-include $(DEPS)

test: $(BIN)
	@for bin in $(BIN); do \
		echo "Running $$bin..."; \
		ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1 ./$$bin || exit 1; \
	done

clean:
	rm -f $(BIN) $(DEPS)
