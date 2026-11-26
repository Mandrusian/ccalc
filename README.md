# ccalc

A cross-platform **C++20** and **Raylib 6.0** scientific calculator featuring a standalone recursive-descent expression engine, responsive desktop & Android UI, history tape, memory registers, and headless CLI evaluation.

## Features

### Expression & Scientific Engine (`ccalc_core`)
- **Pure C++20, zero Raylib dependency** (`include/ccalc/engine.hpp`, `src/engine.cpp`).
- **Recursive-descent parser** supporting:
  - Binary operators: `+`, `-`, `*`, `/`, `%` (floating-point modulo via `std::fmod`), `^` (right-associative exponentiation).
  - Unary operators: `+`, `-` (`-2^2 == -4`, `(-2)^2 == 4`, `2^-2 == 0.25`).
  - Postfix factorial: `!` (non-negative integers up to `170!`, including chained `3!!`).
  - Parentheses `(...)` and implicit multiplication (`2pi`, `2(3+4)`, `(1+2)(3+4)`, `2sin(30)`).
- **Scientific functions**: `sin`, `cos`, `tan`, `asin`, `acos`, `atan`, `sqrt`, `cbrt`, `ln`, `log`, `abs`, `exp`.
- **Constants**: `pi`, `e`, `ans` (last evaluated result).
- **Angle modes**: `AngleMode::Degrees` (default) and `AngleMode::Radians`.
- **Memory registers**: `MC`, `MR`, `M+`, `M-`.
- **Keypad state machine & history tape**: `press_digit`, `press_decimal`, `press_operator`, `press_function`, `append_token`, `evaluate`, `clear`, `clear_entry`, `backspace`, `toggle_sign`, plus scrollable history with result/expression recall.
- **Clean formatting & error handling**: normalizes `-0` to `0`, strips trailing zeros, and surfaces clear division-by-zero, domain, overflow, and syntax errors with automatic recovery on the next digit.

### Raylib 6.0 UI (`ccalc`)
- **Desktop & Android (`PLATFORM_ANDROID`)**: resizable HiDPI window with MSAA 4x on desktop; native fullscreen touch handling on Android (`SHARED` library).
- **Standard & Scientific modes**: toggle between compact `STD` (4x5) and full `SCI` (6x6) layouts.
- **History panel**: side-by-side on wide windows (`>= 760px`), toggleable overlay on compact screens; click a card to recall its result (or Shift+click / right-click to recall the original expression).
- **Status badges & theming**: clickable `DEG`/`RAD` badge, `M` memory badge, Dark/Light theme toggle, and auto-scaling display text.
- **Keyboard & clipboard**: full keyboard + numpad input, `Enter` to evaluate, `Escape` to clear, `Delete` for `CE`, `Tab` to toggle `STD`/`SCI`, and `Ctrl/Cmd+C` / `Ctrl/Cmd+V` clipboard copy/paste.

### Headless CLI (Desktop)
- `--eval "<expr>"`: evaluate an expression and print the result (exits `0` on success, non-zero on error).
- `--deg` / `--rad`: choose angle mode for `--eval` (default: `--deg`).
- `--check`: run built-in engine self-checks and exit.

## Building & Testing

### Prerequisites
- CMake `>= 3.22` and a C++20 compiler (Clang, GCC, or MSVC)
- Ninja (optional, recommended)
- Raylib 5.5 / 6.0 (`brew install raylib` on macOS, or `libraylib-dev` / building Raylib 6.0 from source on Linux; optional if building with `-DBUILD_GUI=OFF`)

### Build & Run Tests
```bash
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure -V
```

To build only the pure C++20 engine and unit tests without Raylib:
```bash
cmake -S . -B build-core -G Ninja -DBUILD_GUI=OFF
cmake --build build-core
ctest --test-dir build-core --output-on-failure -V
```

### CLI Examples
```bash
./build/ccalc --check
./build/ccalc --eval "2 + 3 * (4 - 1)"
./build/ccalc --eval "sin(30) + cos(60)"
./build/ccalc --rad --eval "sin(pi/2)"
```

## Project Layout
```
├── CMakeLists.txt
├── include/ccalc/engine.hpp   # Public pure C++20 engine API
├── src/
│   ├── engine.cpp             # Tokenizer, recursive-descent parser, keypad state machine
│   ├── ui.hpp / ui.cpp        # Responsive Raylib 6.0 UI & keyboard/touch handling
│   └── main.cpp               # Desktop CLI + Raylib entry point (Desktop & Android)
└── tests/
    └── test_engine.cpp        # Comprehensive C++20 unit test suite
```

## License
MIT — see [LICENSE](LICENSE).
