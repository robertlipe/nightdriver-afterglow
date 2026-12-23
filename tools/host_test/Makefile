CXX      ?= clang++
CXXFLAGS ?= -std=gnu++26 -O1 -g -Wall -Wextra -Werror -Wno-unused-parameter -Wno-sign-compare -Wno-unused-private-field -Wno-unused-variable -Wno-macro-redefined \
            -fsanitize=address,undefined -fno-omit-frame-pointer \
            -Ishims -I../../include/

SHIMS := host_shims.h shims/Arduino.h shims/ArduinoJson.h shims/FastLED.h \
         shims/esp_log.h shims/gfxbase.h shims/gfxhex.h shims/globals.h \
         shims/ledstripeffect.h shims/musiceffect.h shims/random_utils.h \
         shims/soundanalyzer.h shims/systemcontainer.h

BIN := test_gfxbase test_effects test_patterns test_patterns_37x23 test_patterns_480x320 test_hex test_strip

.PHONY: all test clean

all: $(BIN)

test_gfxbase: test_gfxbase.cpp $(SHIMS)
	$(CXX) $(CXXFLAGS) $< -o $@

test_effects: test_effects.cpp $(SHIMS)
	$(CXX) $(CXXFLAGS) $< -o $@

test_patterns: test_patterns.cpp $(SHIMS)
	$(CXX) $(CXXFLAGS) $< -o $@

test_patterns_37x23: test_patterns.cpp $(SHIMS)
	$(CXX) $(CXXFLAGS) -DMATRIX_WIDTH=37 -DMATRIX_HEIGHT=23 $< -o $@

test_patterns_480x320: test_patterns.cpp $(SHIMS)
	$(CXX) $(CXXFLAGS) -DMATRIX_WIDTH=480 -DMATRIX_HEIGHT=320 $< -o $@

test_hex: test_hex.cpp $(SHIMS)
	$(CXX) $(CXXFLAGS) $< -o $@

test_strip: test_strip.cpp $(SHIMS)
	$(CXX) $(CXXFLAGS) $< -o $@

test: $(BIN)
	@for bin in $(BIN); do \
		echo "Running $$bin..."; \
		ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1 ./$$bin || exit 1; \
	done

clean:
	rm -f $(BIN)
