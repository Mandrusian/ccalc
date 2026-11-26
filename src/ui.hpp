#ifndef CCALC_UI_HPP
#define CCALC_UI_HPP

#include "ccalc/engine.hpp"

namespace ccalc {

enum class ThemeMode {
    Dark,
    Light
};

enum class KeypadMode {
    Standard,
    Scientific
};

struct UiState {
    ThemeMode theme = ThemeMode::Dark;
    KeypadMode keypad_mode = KeypadMode::Standard;
    bool show_history = false;
    float history_scroll = 0.0f;

    // Touch/mouse drag tracking for scrolling history
    bool dragging_history = false;
    bool history_drag_moved = false;
    float drag_start_y = 0.0f;
    float drag_start_scroll = 0.0f;

    // Subtle clipboard/status toast timer in seconds
    double toast_until = 0.0;
    std::string toast_text;
};

/// Processes desktop keyboard shortcuts and character input into the engine/UI state.
void handle_keyboard_input(CalculatorEngine& engine, UiState& ui);

/// Updates layout hitboxes for the current frame, handles pointer/touch input, and draws the UI.
void update_and_draw_ui(CalculatorEngine& engine, UiState& ui);

}  // namespace ccalc

#endif  // CCALC_UI_HPP
