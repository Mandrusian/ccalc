#ifndef CCALC_ENGINE_HPP
#define CCALC_ENGINE_HPP

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace ccalc {

/// Angle unit used by trigonometric and inverse-trigonometric functions.
enum class AngleMode {
    Degrees,
    Radians
};

/// Error categories produced by expression parsing or evaluation.
enum class ErrorCode {
    None,
    Syntax,
    DivisionByZero,
    Domain,
    Overflow
};

/// Result of evaluating an expression string.
struct EvalResult {
    bool ok = false;
    double value = 0.0;
    std::string formatted;
    ErrorCode error = ErrorCode::None;
    std::string error_message;
};

/// A single evaluated calculation recorded in the history tape.
struct HistoryEntry {
    std::string expression;
    std::string result_text;
    double result_value = 0.0;
    AngleMode angle_mode = AngleMode::Degrees;
};

/**
 * Pure C++20 scientific calculator engine and recursive-descent expression evaluator.
 *
 * Supported grammar and semantics:
 *  - Binary operators: `+`, `-`, `*`, `/`, `%` (floating-point modulo via std::fmod),
 *    `^` (right-associative exponentiation).
 *  - Unary operators: `+`, `-` (lower precedence than `^` on the left, e.g. `-2^2 == -4`).
 *  - Postfix operator: `!` (factorial for non-negative integers up to 170).
 *  - Grouping: `(...)` and implicit multiplication (`2pi`, `2(3+4)`, `(1+2)(3+4)`).
 *  - Functions: `sin`, `cos`, `tan`, `asin`, `acos`, `atan`,
 *    `sqrt`, `cbrt`, `ln`, `log`, `abs`, `exp`.
 *  - Constants: `pi`, `e`, `ans`.
 */
class CalculatorEngine {
public:
    CalculatorEngine() = default;

    /// Evaluates an arbitrary expression against the current angle mode and `ans` value
    /// without mutating display, error, or history state.
    [[nodiscard]] EvalResult evaluate_expression(std::string_view expr) const;

    /// Formats a finite double cleanly without trailing zeros or `-0`.
    [[nodiscard]] static std::string format_number(double val);

    /// Runs an internal suite of engine sanity checks; returns true if all pass.
    [[nodiscard]] static bool run_self_check(std::string* report = nullptr);

    // --- Keypad State Machine ---
    void press_digit(int digit);
    void press_decimal();
    void press_operator(char op);
    void press_function(std::string_view fn);
    void append_token(std::string_view token);
    EvalResult evaluate();
    void clear();
    void clear_entry();
    void backspace();
    void toggle_sign();

    // --- Memory Registers ---
    void memory_clear();
    void memory_recall();
    bool memory_add();
    bool memory_subtract();
    [[nodiscard]] double memory_value() const noexcept { return memory_; }
    [[nodiscard]] bool has_memory() const noexcept { return has_memory_; }

    // --- Angle Mode ---
    void set_angle_mode(AngleMode mode) noexcept { angle_mode_ = mode; }
    [[nodiscard]] AngleMode angle_mode() const noexcept { return angle_mode_; }
    void toggle_angle_mode() noexcept;

    // --- History Tape ---
    [[nodiscard]] const std::vector<HistoryEntry>& history() const noexcept { return history_; }
    bool recall_history(std::size_t index, bool recall_expression = false);
    void clear_history() noexcept { history_.clear(); }

    // --- Display & State Accessors ---
    [[nodiscard]] std::string display() const;
    [[nodiscard]] const std::string& expression() const noexcept { return expression_; }
    [[nodiscard]] const std::string& last_expression() const noexcept { return last_expression_; }
    [[nodiscard]] double last_result() const noexcept { return ans_; }
    [[nodiscard]] bool has_error() const noexcept { return has_error_; }
    [[nodiscard]] ErrorCode error_code() const noexcept { return error_code_; }
    [[nodiscard]] const std::string& error_message() const noexcept { return error_message_; }
    [[nodiscard]] bool just_evaluated() const noexcept { return just_evaluated_; }

private:
    static constexpr std::size_t kMaxHistoryEntries = 200;

    void clear_error_if_needed();
    void push_history(const std::string& expr, const std::string& formatted, double val);

    std::string expression_;
    std::string last_expression_;
    double ans_ = 0.0;
    double memory_ = 0.0;
    bool has_memory_ = false;
    AngleMode angle_mode_ = AngleMode::Degrees;
    bool just_evaluated_ = false;

    bool has_error_ = false;
    ErrorCode error_code_ = ErrorCode::None;
    std::string error_message_;

    std::vector<HistoryEntry> history_;
};

}  // namespace ccalc

#endif  // CCALC_ENGINE_HPP
