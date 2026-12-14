# ccalc

A scientific calculator in C++20 and Raylib 6.0. It has a standalone recursive-descent expression engine, a UI that works on desktop and Android, a history tape, memory registers, and a headless CLI for evaluating expressions.

## Features

### Expression and scientific engine (`ccalc_core`)
- Pure C++20 with no Raylib dependency (`include/ccalc/engine.hpp`, `src/engine.cpp`).
- Recursive-descent parser that handles:
  - Binary operators: `+`, `-`, `*`, `/`, `%` (floating-point modulo via `std::fmod`), `^` (right-associative exponentiation).
  - Unary operators: `+`, `-` (`-2^2 == -4`, `(-2)^2 == 4`, `2^-2 == 0.25`).
  - Postfix factorial: `!` (non-negative integers up to `170!`, including chained `3!!`).
  - Parentheses `(...)` and implicit multiplication (`2pi`, `2(3+4)`, `(1+2)(3+4)`, `2sin(30)`).
- Scientific functions: `sin`, `cos`, `tan`, `asin`, `acos`, `atan`, `sqrt`, `cbrt`, `ln`, `log`, `abs`, `exp`.
- Constants: `pi`, `e`, `ans` (the last evaluated result).
- Angle modes: `AngleMode::Degrees` (default) and `AngleMode::Radians`.
- Memory registers: `MC`, `MR`, `M+`, `M-`.
- A keypad state machine (`press_digit`, `press_decimal`, `press_operator`, `press_function`, `append_token`, `evaluate`, `clear`, `clear_entry`, `backspace`, `toggle_sign`) and a scrollable history tape where you can recall a result or its expression.
- Output formatting turns `-0` into `0` and strips trailing zeros. Division by zero, domain, overflow and syntax errors get a clear message, and the calculator recovers on the next digit you type.

### Raylib 6.0 UI (`ccalc`)
- Runs on desktop and Android (`PLATFORM_ANDROID`). On desktop it's a resizable HiDPI window with MSAA 4x; on Android it's native fullscreen with touch handling (`SHARED` library).
- Standard and scientific modes: switch between the compact `STD` (4x5) and full `SCI` (6x6) layouts.
- History panel: side by side on wide windows (`>= 760px`), a toggleable overlay on compact screens. Click a card to recall its result, or Shift+click / right-click to recall the original expression.
- A clickable `DEG`/`RAD` badge, an `M` badge for memory, a Dark/Light theme toggle, and display text that scales to fit.
- Full keyboard and numpad input: `Enter` evaluates, `Escape` clears, `Delete` is `CE`, `Tab` toggles `STD`/`SCI`, and `Ctrl/Cmd+C` / `Ctrl/Cmd+V` copy and paste.

### Headless CLI (desktop)
- `--eval "<expr>"`: evaluate an expression and print the result (exits `0` on success, non-zero on error).
- `--deg` / `--rad`: angle mode for `--eval` (default: `--deg`).
- `--check`: run the engine's built-in self-checks and exit.

## Building and testing

### Prerequisites
- CMake `>= 3.22` and a C++20 compiler (Clang, GCC, or MSVC)
- Ninja (optional, recommended)
- Raylib 5.5 / 6.0 (`brew install raylib` on macOS, or `libraylib-dev` / building Raylib 6.0 from source on Linux; optional if building with `-DBUILD_GUI=OFF`)

### Build and run tests
```bash
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure -V
```

To build just the C++20 engine and its unit tests without Raylib:
```bash
cmake -S . -B build-core -G Ninja -DBUILD_GUI=OFF
cmake --build build-core
ctest --test-dir build-core --output-on-failure -V
```

### CLI examples
```bash
./build/ccalc --check
./build/ccalc --eval "2 + 3 * (4 - 1)"
./build/ccalc --eval "sin(30) + cos(60)"
./build/ccalc --rad --eval "sin(pi/2)"
```

## Project layout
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
MIT, see [LICENSE](LICENSE).
