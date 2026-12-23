CXX      ?= /usr/bin/clang++
CXXFLAGS ?= -std=gnu++26 -O1 -g -Wall -Wextra -Werror -Wno-unused-parameter -Wno-sign-compare -Wno-unused-private-field -Wno-unused-variable -Wno-macro-redefined -Wno-overloaded-virtual \
            -fsanitize=address,undefined -fno-omit-frame-pointer \
            -Ishims -I../../include/

SHIMS := host_shims.h shims/Adafruit_GFX.h shims/Arduino.h shims/ArduinoJson.h \
         shims/FastLED.h shims/effectmanager.h shims/esp_log.h shims/gfxbase.h \
         shims/gfxfont.h shims/gfxhex.h shims/globals.h shims/ledstripeffect.h \
         shims/musiceffect.h shims/nd_panic.h shims/pixeltypes.h \
         shims/random_utils.h shims/soundanalyzer.h shims/systemcontainer.h

REAL_GFXBASE := ../../src/gfxbase.cpp
REAL_GFXHEX  := ../../src/gfxhex.cpp
HAL_SRC      := host_hal.cpp

BIN := test_gfxbase test_effects test_patterns test_patterns_37x23 test_patterns_480x320 test_hex test_strip

.PHONY: all test clean

all: $(BIN)

test_gfxbase: test_gfxbase.cpp $(SHIMS)
	$(CXX) $(CXXFLAGS) $< -o $@

test_effects: test_effects.cpp $(SHIMS)
	$(CXX) $(CXXFLAGS) $< -o $@

test_patterns: test_patterns.cpp $(REAL_GFXBASE) $(HAL_SRC) $(SHIMS)
	$(CXX) $(CXXFLAGS) -DUSE_MATRIX=1 -DMATRIX_WIDTH=64 -DMATRIX_HEIGHT=64 test_patterns.cpp $(REAL_GFXBASE) $(HAL_SRC) -o $@

test_patterns_37x23: test_patterns.cpp $(REAL_GFXBASE) $(HAL_SRC) $(SHIMS)
	$(CXX) $(CXXFLAGS) -DUSE_MATRIX=1 -DMATRIX_WIDTH=37 -DMATRIX_HEIGHT=23 test_patterns.cpp $(REAL_GFXBASE) $(HAL_SRC) -o $@

test_patterns_480x320: test_patterns.cpp $(REAL_GFXBASE) $(HAL_SRC) $(SHIMS)
	$(CXX) $(CXXFLAGS) -DUSE_MATRIX=1 -DMATRIX_WIDTH=480 -DMATRIX_HEIGHT=320 test_patterns.cpp $(REAL_GFXBASE) $(HAL_SRC) -o $@

test_hex: test_hex.cpp $(REAL_GFXHEX) $(REAL_GFXBASE) $(HAL_SRC) $(SHIMS)
	$(CXX) $(CXXFLAGS) -DHEXAGON=1 -DHEX_RINGS=10 test_hex.cpp $(REAL_GFXHEX) $(REAL_GFXBASE) $(HAL_SRC) -o $@

test_strip: test_strip.cpp $(REAL_GFXBASE) $(HAL_SRC) $(SHIMS)
	$(CXX) $(CXXFLAGS) -DMATRIX_WIDTH=144 -DMATRIX_HEIGHT=1 test_strip.cpp $(REAL_GFXBASE) $(HAL_SRC) -o $@

test: $(BIN)
	@for bin in $(BIN); do \
		echo "Running $$bin..."; \
		ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1 ./$$bin || exit 1; \
	done

clean:
	rm -f $(BIN)
