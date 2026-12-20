# NightDriver Afterglow TODO & Roadmap

## 1. Hexagon & Q*bert (`~/src/hex`)
* [ ] Implement isometric Q*bert arcade simulation on 271-pixel hex grid (per [docs/qbert.md](qbert.md)).

## 2. Hardware Bring-up & Multi-Channel
* [x] **Persistent Display Rotation Setting**: Persist software display rotation (e.g., `rotate 180`) in `DeviceConfig` / settings so inverted/flipped matrices survive power flickers without needing telnet.
* [ ] **LightCrafter-16 IR & `WIZ_RESET_PIN` Gating**: When `ENABLE_ETH=0` on LightCrafter-16 (or before Ethernet init), verify whether `IO3` (`WIZ_RESET_PIN`) needs a board-gated pulse (`-DCONTROLLER_LIGHTCRAFTER16=1`) to release the `U5` (`74LV4066PW,118`) mux for `IR`/`VBUS_DET`/`WIZ580_nINT`/`RS485_DE`.
* [ ] **DDP vs Color Server / `LEDS_AS_MATRIX`**: Decide whether a lightweight DDP UDP receiver sidecar near `src/socketserver.cpp` is worth maintaining (vs directing users to WLED), and retire/resolve any leftover `LEDS_AS_MATRIX` notes.

## 3. Effects Modernization & Engine Optimization
* [ ] **SoulMate (`*SM*`) & Legacy Matrix Effects**:
  * [x] Refactor remaining heavy patterns (`PatternSMFire2021`, `PatternSMFire2012`, `PatternSMNoise`): hoisted loop invariants, replaced per-pixel float divide and `random()`/`%` calls with multiply/`random8()`/branch wrap, fixed `Bri == 256` wrap in `Fire2021`, passed `CRGBPalette16` by const ref and eliminated `static ihue` in `PatternSMNoise`.
  * [x] Audit bounds checking & loop variable underflows (`uint8_t` iterators vs native `int`) across `PatternSM*.h` (0 `uint8_t`/`uint16_t` loops remain; all 5 non-trivial `leds[XY(...)]` sites verified safe/clamped).
* [ ] **Audio/FFT Optimization**: Evaluate replacing `kosme/arduinoFFT` with Espressif’s `esp-dsp` (leveraging ESP32-S3 LX7 PIE vector instructions).

## 4. Core Firmware Modernization (C++26 Standards)
* [ ] **Retire TaskManager VAXian Idle Spinners (`taskmgr.cpp`)**: Replace Dave's legacy VAX-era `IdleTask` busy-loop CPU-burn architecture (`Idle0` and `Idle1` spinning at `tskIDLE_PRIORITY + 1`) with native FreeRTOS idle hooks (`vApplicationIdleHook`) or tickless idle accounting. The current custom idle tasks consume massive CPU cycles simply measuring unspent time, starve priority 0 tasks like `prvIdleTask` (which reaps deleted task memory and stacks), and generate heat on battery/USB devices for zero architectural benefit.
* [x] **Data Structures**: Migrated remaining raw C arrays in `include/effects/matrix/PatternSM*.h` (`PatternSMSunRadiation`, `PatternSMWisp`, `PatternSMNoise`, `PatternSMMetaBalls`, `PatternSMSquaresAndDots`) to value-initialized `std::array` and `.size()`-bounded loops.
* [x] **Memory Operations**: Audited manual `memset`/`memcpy` in network/display buffers and effects; migrated `GFXBase::Clear`, `HUB75GFX::Clear`, `VICESocketServer`/`LEDViewer` `_address`, `PatternCGTetris`, and `PatternSMWisp` to `std::fill_n`/`std::fill`/`std::copy_n`/`= {}`. Kept wire-format/byte-buffer `std::memcpy` (`byte_utils.h`, `websocketserver.h`, `nd_network.cpp`, `socketserver.cpp`, `ledbuffer.cpp`) and overlapping `memmove` (`hub75gfx.cpp`) as intentional.
* [x] **Ownership / Allocations**: Audited raw `new`/`delete`/`malloc`/`calloc`/`free` across `src/` and `include/`; replaced remaining `_leds.reset(new CRGB[count])` (`ledbuffer.cpp`) and `_boids.reset(new Boid[MATRIX_WIDTH])` (`gfxbase.cpp`) with `std::make_unique`. Kept OOM-fallback `malloc`/`free` scratch buffers (`logger.cpp`, `console.cpp`, `debug_cli.cpp`), ArduinoJson's PSRAM `free()` hook (`jsonserializer.cpp`), and `ws281xgfx.cpp`'s `calloc`/`free` for `GFXBase::leds` as intentional.
