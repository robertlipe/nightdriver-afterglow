# NightDriver Afterglow TODO & Roadmap

## 1. Hexagon & Q*bert (`~/src/hex`)
* [ ] Implement isometric Q*bert arcade simulation on 271-pixel hex grid (per [docs/qbert.md](qbert.md)).

## 2. Hardware Bring-up & Multi-Channel
* [x] **Persistent Display Rotation Setting**: Persist software display rotation (e.g., `rotate 180`) in `DeviceConfig` / settings so inverted/flipped matrices survive power flickers without needing telnet.
* [ ] **LightCrafter-16 IR & `WIZ_RESET_PIN` Gating**: When `ENABLE_ETH=0` on LightCrafter-16 (or before Ethernet init), verify whether `IO3` (`WIZ_RESET_PIN`) needs a board-gated pulse (`-DCONTROLLER_LIGHTCRAFTER16=1`) to release the `U5` (`74LV4066PW,118`) mux for `IR`/`VBUS_DET`/`WIZ580_nINT`/`RS485_DE`.
* [ ] **DDP vs Color Server / `LEDS_AS_MATRIX`**: Decide whether a lightweight DDP UDP receiver sidecar near `src/socketserver.cpp` is worth maintaining (vs directing users to WLED), and retire/resolve any leftover `LEDS_AS_MATRIX` notes.

## 3. Effects Modernization & Engine Optimization
* [ ] **SoulMate (`*SM*`) & Legacy Matrix Effects**:
  * [x] Refactor remaining heavy patterns (`PatternSMFire2021`, `PatternSMFire2012` done in PR #135; `PatternSMNoise*` left if needed).
  * [x] Audit bounds checking & loop variable underflows (`uint8_t` iterators vs native `int`) across the 54 matrix effects covered by `tools/host_test/` in PRs #133–#134. *(~15–20 non-network/GIF matrix effects remain untested.)*
* [ ] **Audio/FFT Optimization**: Evaluate replacing `kosme/arduinoFFT` with Espressif’s `esp-dsp` (leveraging ESP32-S3 LX7 PIE vector instructions).

## 4. Core Firmware Modernization (C++26 Standards)
* [x] **Retire TaskManager VAXian Idle Spinners (`taskmgr.cpp`)**: Done — replaced Dave's legacy `Idle0`/`Idle1` busy-loop tasks with a 1 Hz `esp_timer` sampling FreeRTOS's `ulTaskGetIdleRunTimeCounterForCore()` against `portGET_RUN_TIME_COUNTER_VALUE()`, letting the real `IDLE0`/`IDLE1` tasks sleep in `WFI` and feed `task_wdt`.
* [ ] **Data Structures**: Migrate raw C arrays to `std::array` across effects and math classes for bounds safety and range support. *(Salvaged `PatternSMSquaresAndDots`, `PatternSMSunRadiation`, and `PatternSMWisp` in PR #135.)*
* [x] **Memory Operations**: Audited `src/socketserver.cpp`, `src/webserver.cpp`, `src/nd_network.cpp`, `src/gfxbase.cpp`, `src/hub75gfx.cpp` — only 6 bounded, trivially-copyable `memset`/`memcpy` sites remain.
* [x] **Ownership / Allocations**: Audited `src/socketserver.cpp`, `src/webserver.cpp`, `src/nd_network.cpp`, `src/telnetserver.cpp` — 0 raw C++ `new` or `malloc` calls.

## 5. Host-Native Testing & Effect Previewer
* [x] **Host-Native ASan/UBSan Effect Harness**: Done in PRs #132–#134 (`tools/host_test/`). Compiles the real `src/gfxbase.cpp` and `src/gfxhex.cpp` on Linux GCC CI and macOS Clang under `-std=gnu++26 -fsanitize=address,undefined` across **100 distinct effect classes / 207 runs** (`54` matrix × `64×64`/`480×320`, `53` × `37×23`, `24/24` non-audio hex + 271/271 serpentine round-trip, `22` strip, plus `Boid` geometry binaries).
* [x] **Python Capture Protocol Regression Tests (`tools/test_drlc_framing.py`)**: Formalized `DRLC` framing tests (`19x19` hex/rect auto-detect, `271x1` strip with explicit non-hex, `64x64` multi-frame alignment, garbage resync, explicit hex flag) plus `#917` name-based `restore_configuration()` tests in stdlib `unittest`. (Named separately from upstream's `test_nightdriver_client.py` to avoid collision.)

## 6. CodeRabbit Audit Follow-Ups (Preserved Hot from 2026-12-22)

Stacked PRs already landed (merge in order):
* **#121** `fix/audit-tier1-hardening` → `main` (`1fcb3092`)
* **#122** `fix/audit-tier2a-cli-persistence-tasks` → `#121` (`cf5d320e`, `67286f86`)
* **#123** `fix/audit-tier2b-network-webserver` → `#122` (`4e8e42e9`, `d2272cf1`)
* **#124** `fix/audit-tier2c-audio-gfxbase` → `#123` (`0b7e6402`, `972126af`)
* **#125** `fix/audit-tier2d-effectmgr-gfx` → `#124` (`dd04e170`)

To trigger CodeRabbit on #122–#125 after the 1-review/hour allowance resets, comment `@coderabbitai review` on each PR.

### A. From PR #121 CodeRabbit Review (all Minor)
* [x] **`src/socketserver.cpp:519-520` — Partial non-blocking telemetry send** *(valid quick win)*:
  * A short positive return from `send(..., MSG_DONTWAIT)` leaves a truncated 72-byte response on the wire, shifting the next frame boundary.
  * Fixed: Added `else if (cbSent > 0) { debugE(...); break; }` while keeping `EAGAIN`/`EWOULDBLOCK` as a skip.
* [x] **`src/debug_cli.cpp` — `PrintTaskList()` borrowed `pcTaskName`** *(valid minor; PR #122 unified both call sites into `PrintTaskList()`)*:
  * Fixed: Copied `pcTaskName` into owned `std::array<char, configMAX_TASK_NAME_LEN>` snapshots before any console I/O.

### A2. From PR #122–#124 CodeRabbit CLI Reviews (2026-12-22)
* [x] **`src/jsonserializer.cpp:184`** *(PR #122, major — great catch)*: `RemoveJSONFile()` now also removes `.bak` even when the primary is absent so an explicit reset cannot be undone on reboot.
* [x] **`src/debug_cli.cpp:1725-1726`** *(PR #122, minor)*: Overlong lines (>256 chars) now latch `ConsoleSession::LineOverflow()`, report an error on CR, clear the buffer, and skip `RunCommand()`.
* [x] **`src/taskmgr.cpp:325`** *(PR #122, major question)*: Done in PR #129 — `~NightDriverTaskManager()` snapshots & swaps `_vEffectTasks` under `_effectTasksMutex` before calling `vTaskDelete()`.
* [x] **`src/nd_network.cpp:1082`** *(PR #123, major question)*: Clamped tick count after conversion (`std::max<TickType_t>(1, pdMS_TO_TICKS(nextEventMs))`) so 100 Hz tick configs cannot truncate to `0`.
* [x] **`src/nd_network.cpp:1077`** *(PR #123, minor)*: Recomputed remaining reader waits from a fresh `millis()` timestamp after all callbacks finish.
* [x] **`src/webserver.cpp:682`** *(PR #123, minor)*: `WriteWiFiConfig()` now snapshots and rolls back the previous SSID/password pair on write or commit failure.
* *(PR #124 findings — `src/telnetserver.cpp:204` and `src/main.cpp:714` — **already fixed in PR #125** `dd04e170`.)*
* *(PR #125 CLI review bounced on the 3-included-reviews/hr cap; retry in ~1 hr or comment `@coderabbitai review` on #125.)*

### B. Best Caught with Host ASan/UBSan Harness (Section 5)
* [x] **`src/gfxbase.cpp` — Geometry & overlapping copy bounds** *(Done in PR #134)*:
  * Fixed `Caleidoscope6()` (generalized from hardcoded `7 - x` to `half = std::min(_width / 2, _height / 2)`).
  * Fixed `MoveInwardX()` (stopped reading past `_width - 1`, clamped `startY`/`endY`).
  * Fixed `MoveX()` & `MoveY()` (allocation-free `std::gcd` cycle rotation, `delta % w/h`, no overwrite before wrap, no repeated row 0).
  * Verified with `TestRealGFXBaseBugs()` at `64×64`, `37×23`, and `480×320` in `tools/host_test/test_patterns.cpp`.
  * Also fixed `fadePixelToBlackBy(int16_t -> int)` and `getPolarMap()` `uint8_t` overflows on `480×320` in PR #133.

### C. Low-Risk Quick Wins (Fresh Session, Build + `./busy`)
* [x] **`src/debug_cli.cpp:1645`**: Do not append a trailing space after an incomplete common prefix in tab completion (`TabCompletion{suffix, exact}`).
* [x] **`src/jsonserializer.cpp:380-381`** *(won't fix / intentional)*: Keep `RegisterWriter()` returning `void()`. On embedded SPIFFS/LittleFS, save failures indicate full/corrupt/failing flash; retrying blindly hammers flash while `.bak` already preserves the prior good file.
* [x] **`src/deviceconfig.cpp:217`**: Synchronize `String` setters (`SetAndSave`, `SetTimeZone`) and `SerializeToJSON()` snapshots under `_mutex`.
* [x] **`src/deviceconfig.cpp:319`**: Thread `skipWrite` through `SetStripsFromJSON()` and `SetStrips()` when loading strips from JSON.
* [ ] **`src/deviceconfig.cpp:686`** *(deferred)*: Use verified HTTPS (CA bundle / cert validation) for API-key validation — currently no CA bundle exists in the repo, and `PatternWeather.h` also uses `http://`.
* [ ] **`src/webserver.cpp:513-517`** *(deferred — real trap found)*: Reconfiguring server routes on AP ↔ STA mode change cannot call `_server.reset()` because `ESPAsyncWebServer` stores handlers in `std::unique_ptr` while `WebSocketServer` registers embedded `_colorDataSocket`/`_effectChangeSocket` members by address (and in-flight requests can retain deleted handlers).
* [x] **`src/webserver.cpp:522`**: Return `bool` from `SetupCaptivePortalMode()`, set `_captivePortalActive = true` on success, and clear `_isInitialized` on failure so portal setup stays retryable.
* [x] **`tools/nightdriver_client.py`** *(upstream `PlummersSoftwareLLC/NightDriverStrip#917`)*: Match effects by case-insensitive `name` in `restore_configuration()`, warning on missing/ambiguous matches.

### D. Higher-Risk Concurrency / Hardware-Specific Items (Needs Specific Hardware or Careful Lock Audit)
* [x] **`src/taskmgr.cpp:54-55`**: Join/barrier in-flight `esp_timer` callback in `TaskManager` destructor (`_monitorStopping` + `_monitorInCallback` atomics).
* [x] **`src/taskmgr.cpp:232`**: Check FreeRTOS task-creation return codes via `CheckTaskCreated()` and clear handle on failure.
* [x] **`src/taskmgr.cpp:323`, `:345`**: Snapshot & swap `_vEffectTasks` under `_effectTasksMutex` in destructor; release `pTaskParams` immediately on `pdPASS` before locking `_effectTasksMutex`.
* [ ] **`src/taskmgr.cpp:339`** *(deferred — effect-level)*: Ensure effect worker task has exited before destroying borrowed `LEDStripEffect*`.
  * Verify: Build `ws_s3_hub75-64x64`, cycle effects with workers via `./busy` for 2+ loops, check `tasks` and `heap` for leaks/panics.
* [x] **`src/effectmanager.cpp:309-332`**: Return `String` by value from `GetCurrentEffectName()` instead of `const String&` after releasing `_effectsMutex`.
* [x] **`src/effectmanager.cpp:439-444`**: Superseded by earlier refactors — `SaveCurrentEffectIndex()` only calls `FlagWriter()` (atomic flag + notify), with no lock inversion.
* [x] **`src/effectmanager.cpp:1050`**: Thread `skipSave` from `NextEffect()` through `_skipSavePending` into `ApplyEffectChange()`.
  * Verify: Switch/add/delete/reorder effects rapidly via web UI + CLI while `./busy` runs.
* [ ] **`src/soundanalyzer.cpp:547`**: Verify `i2s_channel_read()` timeout units (ms vs ticks; `100 / portTICK_PERIOD_MS` shrinks to `10` if `CONFIG_FREERTOS_HZ == 100`).
* [ ] **`src/soundanalyzer.cpp:603-604`**: Respect `INPUT_PIN` instead of hardcoding ADC1 channel 0 on analog builds.
* [ ] **`src/soundanalyzer.cpp:706`**: Check ADC result width (`TYPE2` 4-byte vs 2-byte) on non-classic ESP32 targets.
* [ ] **`src/soundanalyzer.cpp:622-624`**: Verify `M5.Mic.record()` synchronous vs async completion on M5 targets.
  * Verify: Target-specific builds + live audio input check (note: on Waveshare S3, cold power-cycle if ES7210 wedges across soft reset).

### Confirmed False Positives (Do Not Re-Investigate)
* `src/soundanalyzer.cpp:306` — `_pauseRequested`/`_isPaused` are `std::atomic<bool>`.
* `src/audio.cpp:107` — `PERIOD_FROM_FREQ(f)` expands to `round(...)` (`double`), not unsigned.
* `src/debug_cli.cpp:375` — `FriendlyName()` returns `const String&`, not by value.
* `src/deviceconfig.cpp:170` — `FlagWriter()` only sets an atomic flag and notifies; never invokes callbacks inline.
