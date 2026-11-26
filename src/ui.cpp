#include "ui.hpp"

#include "raylib.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>

namespace ccalc {
namespace {

enum class ButtonRole {
    Digit,
    Operator,
    Function,
    Memory,
    Danger,
    Accent,
    Utility
};

enum class ActionKind {
    None,
    Digit,
    Decimal,
    Operator,
    Function,
    Token,
    Evaluate,
    Clear,
    ClearEntry,
    Backspace,
    ToggleSign,
    MemClear,
    MemRecall,
    MemAdd,
    MemSub,
    ToggleAngle,
    ToggleKeypad,
    ToggleHistory,
    ToggleTheme,
    ClearHistory
};

struct UiButton {
    Rectangle rect{};
    std::string label;
    ButtonRole role = ButtonRole::Digit;
    ActionKind action = ActionKind::None;
    int digit = 0;
    char op = '\0';
    std::string text;
    bool active_highlight = false;
};

struct Palette {
    Color bg;
    Color surface;
    Color surface_alt;
    Color border;
    Color text_primary;
    Color text_muted;
    Color btn_digit;
    Color btn_operator;
    Color btn_function;
    Color btn_memory;
    Color btn_danger;
    Color btn_accent;
    Color btn_utility;
    Color badge_active;
    Color badge_inactive;
    Color error_text;
    Color on_accent;
};

Palette make_palette(ThemeMode mode) {
    if (mode == ThemeMode::Dark) {
        return Palette{
            .bg = {16, 20, 29, 255},
            .surface = {25, 32, 46, 255},
            .surface_alt = {32, 41, 58, 255},
            .border = {54, 68, 94, 255},
            .text_primary = {241, 245, 249, 255},
            .text_muted = {148, 163, 184, 255},
            .btn_digit = {38, 48, 68, 255},
            .btn_operator = {56, 73, 104, 255},
            .btn_function = {30, 41, 61, 255},
            .btn_memory = {34, 44, 63, 255},
            .btn_danger = {168, 48, 56, 255},
            .btn_accent = {37, 99, 235, 255},
            .btn_utility = {46, 58, 82, 255},
            .badge_active = {37, 99, 235, 255},
            .badge_inactive = {35, 45, 64, 255},
            .error_text = {248, 113, 113, 255},
            .on_accent = {255, 255, 255, 255}
        };
    }
    return Palette{
        .bg = {241, 245, 249, 255},
        .surface = {255, 255, 255, 255},
        .surface_alt = {226, 232, 240, 255},
        .border = {203, 213, 225, 255},
        .text_primary = {15, 23, 42, 255},
        .text_muted = {100, 116, 139, 255},
        .btn_digit = {255, 255, 255, 255},
        .btn_operator = {219, 234, 254, 255},
        .btn_function = {238, 242, 247, 255},
        .btn_memory = {226, 232, 240, 255},
        .btn_danger = {220, 38, 38, 255},
        .btn_accent = {37, 99, 235, 255},
        .btn_utility = {226, 232, 240, 255},
        .badge_active = {37, 99, 235, 255},
        .badge_inactive = {226, 232, 240, 255},
        .error_text = {220, 38, 38, 255},
        .on_accent = {255, 255, 255, 255}
    };
}

void draw_rounded_outline(Rectangle rect, float roundness, int segments, float thickness, Color color) {
#if defined(RAYLIB_VERSION_MAJOR) && (RAYLIB_VERSION_MAJOR > 5 || (RAYLIB_VERSION_MAJOR == 5 && RAYLIB_VERSION_MINOR >= 5))
    DrawRectangleRoundedLinesEx(rect, roundness, segments, thickness, color);
#else
    DrawRectangleRoundedLines(rect, roundness, segments, thickness, color);
#endif
}

Color adjust_color(Color c, float factor) {
    auto clamp_byte = [](float v) -> unsigned char {
        return static_cast<unsigned char>(std::clamp(v, 0.0f, 255.0f));
    };
    return Color{
        clamp_byte(static_cast<float>(c.r) * factor),
        clamp_byte(static_cast<float>(c.g) * factor),
        clamp_byte(static_cast<float>(c.b) * factor),
        c.a
    };
}

void set_toast(UiState& ui, const std::string& message) {
    ui.toast_text = message;
    ui.toast_until = GetTime() + 1.3;
}

void execute_action(CalculatorEngine& engine, UiState& ui, const UiButton& btn) {
    switch (btn.action) {
        case ActionKind::None: break;
        case ActionKind::Digit: engine.press_digit(btn.digit); break;
        case ActionKind::Decimal: engine.press_decimal(); break;
        case ActionKind::Operator: engine.press_operator(btn.op); break;
        case ActionKind::Function: engine.press_function(btn.text); break;
        case ActionKind::Token: engine.append_token(btn.text); break;
        case ActionKind::Evaluate: engine.evaluate(); break;
        case ActionKind::Clear: engine.clear(); break;
        case ActionKind::ClearEntry: engine.clear_entry(); break;
        case ActionKind::Backspace: engine.backspace(); break;
        case ActionKind::ToggleSign: engine.toggle_sign(); break;
        case ActionKind::MemClear: engine.memory_clear(); break;
        case ActionKind::MemRecall: engine.memory_recall(); break;
        case ActionKind::MemAdd: engine.memory_add(); break;
        case ActionKind::MemSub: engine.memory_subtract(); break;
        case ActionKind::ToggleAngle: engine.toggle_angle_mode(); break;
        case ActionKind::ToggleKeypad:
            ui.keypad_mode = (ui.keypad_mode == KeypadMode::Standard) ? KeypadMode::Scientific : KeypadMode::Standard;
            break;
        case ActionKind::ToggleHistory:
            ui.show_history = !ui.show_history;
            break;
        case ActionKind::ToggleTheme:
            ui.theme = (ui.theme == ThemeMode::Dark) ? ThemeMode::Light : ThemeMode::Dark;
            break;
        case ActionKind::ClearHistory:
            engine.clear_history();
            ui.history_scroll = 0.0f;
            break;
    }
}

UiButton make_digit_btn(Rectangle rect, int d) {
    return UiButton{rect, std::to_string(d), ButtonRole::Digit, ActionKind::Digit, d, '\0', "", false};
}

UiButton make_op_btn(Rectangle rect, const std::string& lbl, char op) {
    return UiButton{rect, lbl, ButtonRole::Operator, ActionKind::Operator, 0, op, "", false};
}

UiButton make_fn_btn(Rectangle rect, const std::string& lbl, const std::string& fn) {
    return UiButton{rect, lbl, ButtonRole::Function, ActionKind::Function, 0, '\0', fn, false};
}

UiButton make_tok_btn(Rectangle rect, const std::string& lbl, const std::string& tok, ButtonRole role = ButtonRole::Function) {
    return UiButton{rect, lbl, role, ActionKind::Token, 0, '\0', tok, false};
}

UiButton make_simple_btn(Rectangle rect, const std::string& lbl, ActionKind action, ButtonRole role, bool active = false) {
    return UiButton{rect, lbl, role, action, 0, '\0', "", active};
}

UiButton build_cell_button(Rectangle rect, const std::string& key) {
    if (key.size() == 1 && key[0] >= '0' && key[0] <= '9') {
        return make_digit_btn(rect, key[0] - '0');
    }
    if (key == ".") return make_simple_btn(rect, ".", ActionKind::Decimal, ButtonRole::Digit);
    if (key == "+/-") return make_simple_btn(rect, "+/-", ActionKind::ToggleSign, ButtonRole::Digit);
    if (key == "=") return make_simple_btn(rect, "=", ActionKind::Evaluate, ButtonRole::Accent);
    if (key == "C") return make_simple_btn(rect, "C", ActionKind::Clear, ButtonRole::Danger);
    if (key == "CE") return make_simple_btn(rect, "CE", ActionKind::ClearEntry, ButtonRole::Utility);
    if (key == "<-") return make_simple_btn(rect, "<-", ActionKind::Backspace, ButtonRole::Utility);
    if (key == "+") return make_op_btn(rect, "+", '+');
    if (key == "-") return make_op_btn(rect, "-", '-');
    if (key == "*") return make_op_btn(rect, "*", '*');
    if (key == "/") return make_op_btn(rect, "/", '/');
    if (key == "%") return make_op_btn(rect, "%", '%');
    if (key == "^") return make_op_btn(rect, "^", '^');
    if (key == "(" || key == ")" || key == "!") return make_tok_btn(rect, key, key, ButtonRole::Function);
    if (key == "pi" || key == "e" || key == "ans") {
        const std::string lbl = (key == "ans") ? "ANS" : key;
        return make_tok_btn(rect, lbl, key, ButtonRole::Function);
    }
    if (key == "MC") return make_simple_btn(rect, "MC", ActionKind::MemClear, ButtonRole::Memory);
    if (key == "MR") return make_simple_btn(rect, "MR", ActionKind::MemRecall, ButtonRole::Memory);
    if (key == "M+") return make_simple_btn(rect, "M+", ActionKind::MemAdd, ButtonRole::Memory);
    if (key == "M-") return make_simple_btn(rect, "M-", ActionKind::MemSub, ButtonRole::Memory);
    return make_fn_btn(rect, key, key);
}

void draw_button(const UiButton& btn, const Palette& pal, Vector2 pointer, bool pointer_down) {
    Color base = pal.btn_digit;
    Color fg = pal.text_primary;

    switch (btn.role) {
        case ButtonRole::Digit: base = pal.btn_digit; break;
        case ButtonRole::Operator: base = pal.btn_operator; break;
        case ButtonRole::Function: base = pal.btn_function; break;
        case ButtonRole::Memory: base = pal.btn_memory; break;
        case ButtonRole::Danger:
            base = pal.btn_danger;
            fg = pal.on_accent;
            break;
        case ButtonRole::Accent:
            base = pal.btn_accent;
            fg = pal.on_accent;
            break;
        case ButtonRole::Utility:
            base = btn.active_highlight ? pal.badge_active : pal.btn_utility;
            if (btn.active_highlight) fg = pal.on_accent;
            break;
    }

    const bool hovered = CheckCollisionPointRec(pointer, btn.rect);
    Color fill = base;
    if (hovered && pointer_down) {
        fill = adjust_color(base, 0.78f);
    } else if (hovered) {
        fill = adjust_color(base, 1.12f);
    }

    const float roundness = std::min(0.28f, 12.0f / std::max(1.0f, std::min(btn.rect.width, btn.rect.height)));
    DrawRectangleRounded(btn.rect, roundness, 6, fill);
    draw_rounded_outline(btn.rect, roundness, 6, 1.0f, pal.border);

    int font_size = static_cast<int>(std::clamp(btn.rect.height * 0.40f, 13.0f, 24.0f));
    while (font_size > 11 && MeasureText(btn.label.c_str(), font_size) > static_cast<int>(btn.rect.width - 10.0f)) {
        font_size -= 2;
    }
    const int text_w = MeasureText(btn.label.c_str(), font_size);
    const int text_x = static_cast<int>(btn.rect.x + (btn.rect.width - static_cast<float>(text_w)) * 0.5f);
    const int text_y = static_cast<int>(btn.rect.y + (btn.rect.height - static_cast<float>(font_size)) * 0.5f);
    DrawText(btn.label.c_str(), text_x, text_y, font_size, fg);
}

void paste_clipboard_into_engine(CalculatorEngine& engine, UiState& ui) {
    const char* clip = GetClipboardText();
    if (clip == nullptr || clip[0] == '\0') {
        return;
    }
    std::string sanitized;
    for (std::size_t i = 0; clip[i] != '\0'; ++i) {
        const char ch = clip[i];
        if (std::isspace(static_cast<unsigned char>(ch)) != 0) {
            continue;
        }
        if (std::isalnum(static_cast<unsigned char>(ch)) != 0 ||
            ch == '.' || ch == '+' || ch == '-' || ch == '*' || ch == '/' ||
            ch == '%' || ch == '^' || ch == '!' || ch == '(' || ch == ')') {
            sanitized.push_back(ch);
        }
    }
    if (!sanitized.empty()) {
        engine.append_token(sanitized);
        set_toast(ui, "Pasted");
    }
}

struct PointerState {
    Vector2 pos{-1000.0f, -1000.0f};
    bool just_pressed = false;
    bool down = false;
    bool right_just_pressed = false;
    bool shift_held = false;
};

PointerState poll_pointer() {
    PointerState p;
#if defined(PLATFORM_ANDROID)
    if (GetTouchPointCount() > 0) {
        p.pos = GetTouchPosition(0);
        p.down = true;
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            p.just_pressed = true;
        }
    } else if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        p.pos = GetMousePosition();
        p.just_pressed = true;
        p.down = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    } else {
        p.pos = GetMousePosition();
        p.down = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    }
#else
    p.pos = GetMousePosition();
    p.down = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    p.just_pressed = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    p.right_just_pressed = IsMouseButtonPressed(MOUSE_BUTTON_RIGHT);
    p.shift_held = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
#endif
    return p;
}

}  // namespace

void handle_keyboard_input(CalculatorEngine& engine, UiState& ui) {
#if defined(PLATFORM_ANDROID)
    (void)engine;
    (void)ui;
    return;
#else
    const bool ctrl_or_cmd = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL) ||
                             IsKeyDown(KEY_LEFT_SUPER) || IsKeyDown(KEY_RIGHT_SUPER);

    if (ctrl_or_cmd) {
        if (IsKeyPressed(KEY_C)) {
            SetClipboardText(engine.display().c_str());
            set_toast(ui, "Copied");
        }
        if (IsKeyPressed(KEY_V)) {
            paste_clipboard_into_engine(engine, ui);
        }
        if (IsKeyPressed(KEY_H)) {
            ui.show_history = !ui.show_history;
        }
        if (IsKeyPressed(KEY_T)) {
            ui.theme = (ui.theme == ThemeMode::Dark) ? ThemeMode::Light : ThemeMode::Dark;
        }
        if (IsKeyPressed(KEY_M)) {
            ui.keypad_mode = (ui.keypad_mode == KeypadMode::Standard) ? KeypadMode::Scientific : KeypadMode::Standard;
        }
        return;
    }

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) {
        engine.evaluate();
    }
    if (IsKeyPressed(KEY_BACKSPACE)) {
        engine.backspace();
    }
    if (IsKeyPressed(KEY_ESCAPE)) {
        engine.clear();
    }
    if (IsKeyPressed(KEY_DELETE)) {
        engine.clear_entry();
    }
    if (IsKeyPressed(KEY_TAB)) {
        ui.keypad_mode = (ui.keypad_mode == KeypadMode::Standard) ? KeypadMode::Scientific : KeypadMode::Standard;
    }

    // Character stream handles digits, shifted symbols (`(`, `)`, `%`, `^`, `!`, `*`, `+`), and letters cleanly.
    bool seen_char[128] = {};
    int cp = GetCharPressed();
    while (cp > 0) {
        if (cp < 128) {
            seen_char[cp] = true;
        }
        if (cp >= '0' && cp <= '9') {
            engine.press_digit(cp - '0');
        } else if (cp == '.') {
            engine.press_decimal();
        } else if (cp == '+' || cp == '-' || cp == '*' || cp == '/' || cp == '%' || cp == '^') {
            engine.press_operator(static_cast<char>(cp));
        } else if (cp == '=') {
            engine.evaluate();
        } else if (cp == '(' || cp == ')' || cp == '!') {
            engine.append_token(std::string(1, static_cast<char>(cp)));
        } else if ((cp >= 'a' && cp <= 'z') || (cp >= 'A' && cp <= 'Z')) {
            const char lower = static_cast<char>(std::tolower(cp));
            engine.append_token(std::string(1, lower));
        }
        cp = GetCharPressed();
    }

    // Numpad fallback only for keys that did not already produce a character in GetCharPressed().
    if (!seen_char[static_cast<int>('0')] && IsKeyPressed(KEY_KP_0)) engine.press_digit(0);
    if (!seen_char[static_cast<int>('1')] && IsKeyPressed(KEY_KP_1)) engine.press_digit(1);
    if (!seen_char[static_cast<int>('2')] && IsKeyPressed(KEY_KP_2)) engine.press_digit(2);
    if (!seen_char[static_cast<int>('3')] && IsKeyPressed(KEY_KP_3)) engine.press_digit(3);
    if (!seen_char[static_cast<int>('4')] && IsKeyPressed(KEY_KP_4)) engine.press_digit(4);
    if (!seen_char[static_cast<int>('5')] && IsKeyPressed(KEY_KP_5)) engine.press_digit(5);
    if (!seen_char[static_cast<int>('6')] && IsKeyPressed(KEY_KP_6)) engine.press_digit(6);
    if (!seen_char[static_cast<int>('7')] && IsKeyPressed(KEY_KP_7)) engine.press_digit(7);
    if (!seen_char[static_cast<int>('8')] && IsKeyPressed(KEY_KP_8)) engine.press_digit(8);
    if (!seen_char[static_cast<int>('9')] && IsKeyPressed(KEY_KP_9)) engine.press_digit(9);
    if (!seen_char[static_cast<int>('.')] && IsKeyPressed(KEY_KP_DECIMAL)) engine.press_decimal();
    if (!seen_char[static_cast<int>('+')] && IsKeyPressed(KEY_KP_ADD)) engine.press_operator('+');
    if (!seen_char[static_cast<int>('-')] && IsKeyPressed(KEY_KP_SUBTRACT)) engine.press_operator('-');
    if (!seen_char[static_cast<int>('*')] && IsKeyPressed(KEY_KP_MULTIPLY)) engine.press_operator('*');
    if (!seen_char[static_cast<int>('/')] && IsKeyPressed(KEY_KP_DIVIDE)) engine.press_operator('/');
    if (!seen_char[static_cast<int>('=')] && IsKeyPressed(KEY_KP_EQUAL)) engine.evaluate();
#endif
}

void update_and_draw_ui(CalculatorEngine& engine, UiState& ui) {
    const float screen_w = static_cast<float>(GetScreenWidth());
    const float screen_h = static_cast<float>(GetScreenHeight());
    const Palette pal = make_palette(ui.theme);
    const PointerState pointer = poll_pointer();

    const float pad = std::clamp(std::min(screen_w, screen_h) * 0.025f, 10.0f, 20.0f);
    const float gap = std::clamp(pad * 0.55f, 6.0f, 12.0f);

    const bool wide_split_history = ui.show_history && (screen_w >= 760.0f);
    const bool compact_history_overlay = ui.show_history && !wide_split_history;
    const float history_panel_w = wide_split_history ? std::clamp(screen_w * 0.34f, 240.0f, 340.0f) : 0.0f;
    const float calc_w = screen_w - (pad * 2.0f) - (wide_split_history ? (history_panel_w + gap) : 0.0f);

    // --- Top Toolbar ---
    const float top_bar_h = 34.0f;
    std::vector<UiButton> buttons;

    const float badge_w = 56.0f;
    const float mem_badge_w = 34.0f;
    buttons.push_back(make_simple_btn(
        Rectangle{pad, pad, badge_w, top_bar_h},
        engine.angle_mode() == AngleMode::Degrees ? "DEG" : "RAD",
        ActionKind::ToggleAngle,
        ButtonRole::Utility,
        true));

    // Memory indicator pill (clicking recalls memory if active)
    buttons.push_back(make_simple_btn(
        Rectangle{pad + badge_w + 6.0f, pad, mem_badge_w, top_bar_h},
        "M",
        engine.has_memory() ? ActionKind::MemRecall : ActionKind::None,
        ButtonRole::Utility,
        engine.has_memory()));

    // Right-aligned toolbar toggles: Theme, History, Keypad Mode
    const float toggle_w = std::clamp((calc_w - badge_w - mem_badge_w - 28.0f) / 3.0f, 52.0f, 84.0f);
    const float right_edge = pad + calc_w;
    buttons.push_back(make_simple_btn(
        Rectangle{right_edge - toggle_w, pad, toggle_w, top_bar_h},
        ui.theme == ThemeMode::Dark ? "LIGHT" : "DARK",
        ActionKind::ToggleTheme,
        ButtonRole::Utility));
    buttons.push_back(make_simple_btn(
        Rectangle{right_edge - (toggle_w * 2.0f + 6.0f), pad, toggle_w, top_bar_h},
        "HIS",
        ActionKind::ToggleHistory,
        ButtonRole::Utility,
        ui.show_history));
    buttons.push_back(make_simple_btn(
        Rectangle{right_edge - (toggle_w * 3.0f + 12.0f), pad, toggle_w, top_bar_h},
        ui.keypad_mode == KeypadMode::Standard ? "SCI" : "STD",
        ActionKind::ToggleKeypad,
        ButtonRole::Utility,
        ui.keypad_mode == KeypadMode::Scientific));

    // --- Display Panel ---
    const float display_y = pad + top_bar_h + gap;
    const float display_h = std::clamp(screen_h * 0.18f, 100.0f, 165.0f);
    const Rectangle display_rect{pad, display_y, calc_w, display_h};

    // --- Slim Memory + Utility Strip ---
    const float strip_y = display_y + display_h + gap;
    const float strip_h = 34.0f;
    const std::vector<std::string> strip_keys =
        (ui.keypad_mode == KeypadMode::Scientific)
            ? std::vector<std::string>{"MC", "MR", "M+", "M-", "ANS", "%", "CE", "C"}
            : std::vector<std::string>{"MC", "MR", "M+", "M-", "ANS"};

    const float strip_btn_w = (calc_w - gap * static_cast<float>(strip_keys.size() - 1)) /
                              static_cast<float>(strip_keys.size());
    if (!compact_history_overlay) {
        for (std::size_t i = 0; i < strip_keys.size(); ++i) {
            const Rectangle r{
                pad + static_cast<float>(i) * (strip_btn_w + gap),
                strip_y,
                strip_btn_w,
                strip_h
            };
            buttons.push_back(build_cell_button(r, strip_keys[i]));
        }
    }

    // --- Main Keypad Grid ---
    const float grid_y = strip_y + strip_h + gap;
    const float grid_h = screen_h - grid_y - pad;

    int cols = 4;
    int rows = 5;
    std::vector<std::string> grid_keys;
    if (ui.keypad_mode == KeypadMode::Standard) {
        cols = 4;
        rows = 5;
        grid_keys = {
            "C",   "<-", "%", "/",
            "7",   "8",  "9", "*",
            "4",   "5",  "6", "-",
            "1",   "2",  "3", "+",
            "+/-", "0",  ".", "="
        };
    } else {
        cols = 6;
        rows = 6;
        grid_keys = {
            "sin",  "cos",  "tan",  "(",   ")",  "<-",
            "asin", "acos", "atan", "^",   "!",  "/",
            "sqrt", "cbrt", "7",    "8",   "9",  "*",
            "ln",   "log",  "4",    "5",   "6",  "-",
            "exp",  "abs",  "1",    "2",   "3",  "+",
            "pi",   "e",    "+/-",  "0",   ".",  "="
        };
    }

    const float btn_w = (calc_w - gap * static_cast<float>(cols - 1)) / static_cast<float>(cols);
    const float btn_h = (grid_h - gap * static_cast<float>(rows - 1)) / static_cast<float>(rows);

    const Rectangle history_rect = wide_split_history
        ? Rectangle{pad + calc_w + gap, pad, history_panel_w, screen_h - pad * 2.0f}
        : Rectangle{pad, display_y + display_h + gap, calc_w, screen_h - (display_y + display_h + gap) - pad};

    if (!compact_history_overlay) {
        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                const std::size_t idx = static_cast<std::size_t>(r * cols + c);
                const Rectangle b_rect{
                    pad + static_cast<float>(c) * (btn_w + gap),
                    grid_y + static_cast<float>(r) * (btn_h + gap),
                    btn_w,
                    btn_h
                };
                buttons.push_back(build_cell_button(b_rect, grid_keys[idx]));
            }
        }
    }

    // History clear button (if history panel visible)
    UiButton history_clear_btn{};
    bool has_history_clear_btn = false;
    if (ui.show_history) {
        history_clear_btn = make_simple_btn(
            Rectangle{history_rect.x + history_rect.width - 74.0f, history_rect.y + 10.0f, 62.0f, 28.0f},
            "Clear",
            ActionKind::ClearHistory,
            ButtonRole::Utility);
        has_history_clear_btn = true;
    }

    // --- Input Dispatch ---
    if (pointer.just_pressed) {
        bool consumed = false;
        for (const UiButton& btn : buttons) {
            if (CheckCollisionPointRec(pointer.pos, btn.rect)) {
                execute_action(engine, ui, btn);
                consumed = true;
                break;
            }
        }
        if (!consumed && has_history_clear_btn && CheckCollisionPointRec(pointer.pos, history_clear_btn.rect)) {
            execute_action(engine, ui, history_clear_btn);
            consumed = true;
        }
        if (!consumed && CheckCollisionPointRec(pointer.pos, display_rect)) {
            SetClipboardText(engine.display().c_str());
            set_toast(ui, "Copied");
        }
    }

    // History scrolling & entry click
    const Rectangle history_list_rect{
        history_rect.x + 8.0f,
        history_rect.y + 46.0f,
        history_rect.width - 16.0f,
        std::max(10.0f, history_rect.height - 54.0f)
    };
    const float item_h = 58.0f;
    const float item_gap = 8.0f;
    const float total_content_h = static_cast<float>(engine.history().size()) * (item_h + item_gap);
    const float max_scroll = std::max(0.0f, total_content_h - history_list_rect.height);

    if (ui.show_history) {
        auto recall_at_y = [&](float y, bool recall_expr) {
            const float rel_y = (y - history_list_rect.y) + ui.history_scroll;
            const int visual_idx = static_cast<int>(rel_y / (item_h + item_gap));
            const int count = static_cast<int>(engine.history().size());
            if (visual_idx >= 0 && visual_idx < count) {
                const std::size_t real_idx = static_cast<std::size_t>(count - 1 - visual_idx);
                engine.recall_history(real_idx, recall_expr);
                if (compact_history_overlay) {
                    ui.show_history = false;
                }
            }
        };

        if (CheckCollisionPointRec(pointer.pos, history_list_rect)) {
            const float wheel = GetMouseWheelMove();
            if (wheel != 0.0f) {
                ui.history_scroll = std::clamp(ui.history_scroll - wheel * 36.0f, 0.0f, max_scroll);
            }
            if (pointer.right_just_pressed) {
                recall_at_y(pointer.pos.y, true);
            }
        }
        if (pointer.just_pressed && CheckCollisionPointRec(pointer.pos, history_list_rect)) {
            ui.dragging_history = true;
            ui.history_drag_moved = false;
            ui.drag_start_y = pointer.pos.y;
            ui.drag_start_scroll = ui.history_scroll;
        }
        if (ui.dragging_history && pointer.down) {
            const float delta = pointer.pos.y - ui.drag_start_y;
            if (std::fabs(delta) > 6.0f) {
                ui.history_drag_moved = true;
                ui.history_scroll = std::clamp(ui.drag_start_scroll - delta, 0.0f, max_scroll);
            }
        }
        if (!pointer.down && ui.dragging_history) {
            if (!ui.history_drag_moved && CheckCollisionPointRec(pointer.pos, history_list_rect)) {
                recall_at_y(pointer.pos.y, pointer.shift_held);
            }
            ui.dragging_history = false;
        }
        ui.history_scroll = std::clamp(ui.history_scroll, 0.0f, max_scroll);
    }

    // --- Drawing ---
    BeginDrawing();
    ClearBackground(pal.bg);

    // Draw Display Panel
    DrawRectangleRounded(display_rect, 0.12f, 8, pal.surface);
    draw_rounded_outline(display_rect, 0.12f, 8, 1.5f, pal.border);

    if (engine.has_memory()) {
        const std::string mem_lbl = "M = " + CalculatorEngine::format_number(engine.memory_value());
        DrawText(mem_lbl.c_str(), static_cast<int>(display_rect.x + 14.0f), static_cast<int>(display_rect.y + 12.0f), 14, pal.text_muted);
    }

    if (!engine.last_expression().empty()) {
        const std::string& sub = engine.last_expression();
        int sub_size = 18;
        while (sub_size > 12 && MeasureText(sub.c_str(), sub_size) > static_cast<int>(display_rect.width - 140.0f)) {
            sub_size -= 2;
        }
        const int sub_w = MeasureText(sub.c_str(), sub_size);
        DrawText(sub.c_str(),
                 static_cast<int>(display_rect.x + display_rect.width - 16.0f - static_cast<float>(sub_w)),
                 static_cast<int>(display_rect.y + 12.0f),
                 sub_size,
                 pal.text_muted);
    }

    const std::string disp_text = engine.display();
    int main_font = static_cast<int>(std::clamp(display_rect.height * 0.40f, 28.0f, 48.0f));
    while (main_font > 16 && MeasureText(disp_text.c_str(), main_font) > static_cast<int>(display_rect.width - 28.0f)) {
        main_font -= 2;
    }
    const int disp_w = MeasureText(disp_text.c_str(), main_font);
    const Color disp_color = engine.has_error() ? pal.error_text : pal.text_primary;
    DrawText(disp_text.c_str(),
             static_cast<int>(display_rect.x + display_rect.width - 16.0f - static_cast<float>(disp_w)),
             static_cast<int>(display_rect.y + display_rect.height - static_cast<float>(main_font) - 14.0f),
             main_font,
             disp_color);

    // Subtle toast pill (e.g. "Copied")
    if (GetTime() < ui.toast_until && !ui.toast_text.empty()) {
        const int tw = MeasureText(ui.toast_text.c_str(), 14);
        const Rectangle toast_r{display_rect.x + 12.0f, display_rect.y + display_rect.height - 32.0f, static_cast<float>(tw + 16), 22.0f};
        DrawRectangleRounded(toast_r, 0.4f, 6, pal.badge_active);
        DrawText(ui.toast_text.c_str(), static_cast<int>(toast_r.x + 8.0f), static_cast<int>(toast_r.y + 4.0f), 14, pal.on_accent);
    }

    // Draw Buttons
    for (const UiButton& btn : buttons) {
        draw_button(btn, pal, pointer.pos, pointer.down);
    }

    // Draw History Panel (side panel or compact overlay)
    if (ui.show_history) {
        DrawRectangleRounded(history_rect, 0.06f, 8, pal.surface);
        draw_rounded_outline(history_rect, 0.06f, 8, 1.5f, pal.border);
        DrawText("History", static_cast<int>(history_rect.x + 14.0f), static_cast<int>(history_rect.y + 14.0f), 20, pal.text_primary);
        if (has_history_clear_btn) {
            draw_button(history_clear_btn, pal, pointer.pos, pointer.down);
        }

        if (engine.history().empty()) {
            const char* empty_msg = "No calculations yet";
            const int ew = MeasureText(empty_msg, 16);
            DrawText(empty_msg,
                     static_cast<int>(history_list_rect.x + (history_list_rect.width - static_cast<float>(ew)) * 0.5f),
                     static_cast<int>(history_list_rect.y + 40.0f),
                     16,
                     pal.text_muted);
        } else {
            BeginScissorMode(
                static_cast<int>(history_list_rect.x),
                static_cast<int>(history_list_rect.y),
                static_cast<int>(history_list_rect.width),
                static_cast<int>(history_list_rect.height));

            const int count = static_cast<int>(engine.history().size());
            for (int v = 0; v < count; ++v) {
                const std::size_t idx = static_cast<std::size_t>(count - 1 - v);
                const HistoryEntry& entry = engine.history()[idx];
                const float iy = history_list_rect.y + static_cast<float>(v) * (item_h + item_gap) - ui.history_scroll;
                if (iy + item_h < history_list_rect.y || iy > history_list_rect.y + history_list_rect.height) {
                    continue;
                }

                const Rectangle card{history_list_rect.x, iy, history_list_rect.width, item_h};
                const bool card_hover = CheckCollisionPointRec(pointer.pos, card);
                DrawRectangleRounded(card, 0.14f, 6, card_hover ? adjust_color(pal.surface_alt, 1.08f) : pal.surface_alt);
                draw_rounded_outline(card, 0.14f, 6, 1.0f, pal.border);

                const std::string mode_tag = (entry.angle_mode == AngleMode::Degrees) ? "DEG" : "RAD";
                DrawText(mode_tag.c_str(), static_cast<int>(card.x + 10.0f), static_cast<int>(card.y + 8.0f), 12, pal.text_muted);

                const std::string expr_lbl = entry.expression + " =";
                int expr_sz = 15;
                while (expr_sz > 11 && MeasureText(expr_lbl.c_str(), expr_sz) > static_cast<int>(card.width - 56.0f)) {
                    --expr_sz;
                }
                const int expr_w = MeasureText(expr_lbl.c_str(), expr_sz);
                DrawText(expr_lbl.c_str(),
                         static_cast<int>(card.x + card.width - 10.0f - static_cast<float>(expr_w)),
                         static_cast<int>(card.y + 8.0f),
                         expr_sz,
                         pal.text_muted);

                int res_sz = 22;
                while (res_sz > 14 && MeasureText(entry.result_text.c_str(), res_sz) > static_cast<int>(card.width - 20.0f)) {
                    --res_sz;
                }
                const int res_w = MeasureText(entry.result_text.c_str(), res_sz);
                DrawText(entry.result_text.c_str(),
                         static_cast<int>(card.x + card.width - 10.0f - static_cast<float>(res_w)),
                         static_cast<int>(card.y + card.height - static_cast<float>(res_sz) - 8.0f),
                         res_sz,
                         pal.text_primary);
            }

            EndScissorMode();
        }
    }

    EndDrawing();
}

}  // namespace ccalc
