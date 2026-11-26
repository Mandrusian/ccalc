#include "ccalc/engine.hpp"
#include "ui.hpp"

#include "raylib.h"

#include <iostream>
#include <optional>
#include <string>
#include <string_view>

namespace {

#if !defined(PLATFORM_ANDROID)
void print_usage() {
    std::cout << "ccalc - C++20 & Raylib 6.0 Scientific Calculator\n"
              << "Usage:\n"
              << "  ccalc                       Launch interactive GUI\n"
              << "  ccalc --eval \"<expr>\"       Evaluate expression and exit\n"
              << "  ccalc --deg | --rad         Set angle mode for --eval (default: --deg)\n"
              << "  ccalc --check               Run built-in engine self-check and exit\n"
              << "  ccalc --help                Show this help message\n";
}

std::optional<int> handle_cli(int argc, char** argv) {
    if (argc <= 1) {
        return std::nullopt;
    }

    ccalc::AngleMode mode = ccalc::AngleMode::Degrees;
    bool run_check = false;
    std::optional<std::string> eval_expr;

    for (int i = 1; i < argc; ++i) {
        const std::string_view arg(argv[i]);
        if (arg == "--help" || arg == "-h") {
            print_usage();
            return 0;
        }
        if (arg == "--check") {
            run_check = true;
        } else if (arg == "--deg") {
            mode = ccalc::AngleMode::Degrees;
        } else if (arg == "--rad") {
            mode = ccalc::AngleMode::Radians;
        } else if (arg == "--eval") {
            if (i + 1 >= argc) {
                std::cerr << "Error: --eval requires an expression argument\n";
                return 2;
            }
            eval_expr = argv[++i];
        } else {
            std::cerr << "Error: Unknown option '" << arg << "'\n";
            print_usage();
            return 2;
        }
    }

    if (run_check) {
        std::string report;
        const bool ok = ccalc::CalculatorEngine::run_self_check(&report);
        std::cout << report;
        return ok ? 0 : 1;
    }

    if (eval_expr.has_value()) {
        ccalc::CalculatorEngine engine;
        engine.set_angle_mode(mode);
        const ccalc::EvalResult res = engine.evaluate_expression(*eval_expr);
        if (!res.ok) {
            std::cerr << "Error: " << res.error_message << "\n";
            return 1;
        }
        std::cout << res.formatted << "\n";
        return 0;
    }

    // e.g. `ccalc --rad` launched directly into GUI with Radian mode? Allow GUI launch!
    return std::nullopt;
}
#endif

}  // namespace

int main(int argc, char** argv) {
#if !defined(PLATFORM_ANDROID)
    if (const auto exit_code = handle_cli(argc, argv); exit_code.has_value()) {
        return *exit_code;
    }

    ccalc::AngleMode initial_mode = ccalc::AngleMode::Degrees;
    for (int i = 1; i < argc; ++i) {
        if (std::string_view(argv[i]) == "--rad") {
            initial_mode = ccalc::AngleMode::Radians;
        }
    }

    SetConfigFlags(FLAG_WINDOW_HIGHDPI | FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
    InitWindow(480, 760, "ccalc");
    SetWindowMinSize(360, 560);
    SetExitKey(KEY_NULL);  // Keep Escape dedicated to Clear rather than closing the app.
    SetTargetFPS(60);
#else
    (void)argc;
    (void)argv;
    ccalc::AngleMode initial_mode = ccalc::AngleMode::Degrees;
    InitWindow(0, 0, "ccalc");
    SetTargetFPS(60);
#endif

    ccalc::CalculatorEngine engine;
    engine.set_angle_mode(initial_mode);
    ccalc::UiState ui;

    while (!WindowShouldClose()) {
        ccalc::handle_keyboard_input(engine, ui);
        ccalc::update_and_draw_ui(engine, ui);
    }

    CloseWindow();
    return 0;
}
