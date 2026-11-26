#include "ccalc/engine.hpp"

#include <cmath>
#include <functional>
#include <iostream>
#include <numbers>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

struct TestCase {
    std::string name;
    std::function<void()> fn;
};

struct AssertionFailure : std::runtime_error {
    using std::runtime_error::runtime_error;
};

#define CHECK_TRUE(cond)                                                                      \
    do {                                                                                      \
        if (!(cond)) {                                                                        \
            std::ostringstream oss;                                                           \
            oss << __FILE__ << ":" << __LINE__ << ": expected true: " #cond;                  \
            throw AssertionFailure(oss.str());                                                \
        }                                                                                     \
    } while (false)

#define CHECK_EQ(actual, expected)                                                            \
    do {                                                                                      \
        const auto& a_val = (actual);                                                         \
        const auto& e_val = (expected);                                                       \
        if (!(a_val == e_val)) {                                                              \
            std::ostringstream oss;                                                           \
            oss << __FILE__ << ":" << __LINE__ << ": expected [" << e_val << "] got ["        \
                << a_val << "]";                                                              \
            throw AssertionFailure(oss.str());                                                \
        }                                                                                     \
    } while (false)

#define CHECK_NEAR(actual, expected, eps)                                                     \
    do {                                                                                      \
        const double a_val = (actual);                                                        \
        const double e_val = (expected);                                                      \
        if (!std::isfinite(a_val) || std::fabs(a_val - e_val) > (eps)) {                      \
            std::ostringstream oss;                                                           \
            oss << __FILE__ << ":" << __LINE__ << ": expected " << e_val << " +- " << (eps)   \
                << " got " << a_val;                                                          \
            throw AssertionFailure(oss.str());                                                \
        }                                                                                     \
    } while (false)

void expect_ok(ccalc::CalculatorEngine& eng, std::string_view expr, double expected, double eps = 1e-11) {
    const ccalc::EvalResult res = eng.evaluate_expression(expr);
    if (!res.ok) {
        throw AssertionFailure("Expression '" + std::string(expr) + "' failed: " + res.error_message);
    }
    CHECK_NEAR(res.value, expected, eps);
}

void expect_err(ccalc::CalculatorEngine& eng, std::string_view expr, ccalc::ErrorCode expected_code) {
    const ccalc::EvalResult res = eng.evaluate_expression(expr);
    if (res.ok) {
        throw AssertionFailure("Expected error for '" + std::string(expr) + "', got " + res.formatted);
    }
    CHECK_EQ(static_cast<int>(res.error), static_cast<int>(expected_code));
}

}  // namespace

int main() {
    std::vector<TestCase> tests;
    auto add_test = [&](std::string name, std::function<void()> fn) {
        tests.push_back(TestCase{std::move(name), std::move(fn)});
    };

    // 1-6: Basic Arithmetic & Precedence
    add_test("basic_addition_subtraction", [] {
        ccalc::CalculatorEngine eng;
        expect_ok(eng, "12 + 34 - 6", 40.0);
    });

    add_test("operator_precedence_and_parens", [] {
        ccalc::CalculatorEngine eng;
        expect_ok(eng, "2 + 3 * (4 - 1)", 11.0);
        expect_ok(eng, "(2 + 3) * (4 - 1)", 15.0);
        expect_ok(eng, "100 / (5 * 4) + 2", 7.0);
    });

    add_test("modulo_floating_and_negative", [] {
        ccalc::CalculatorEngine eng;
        expect_ok(eng, "10 % 3", 1.0);
        expect_ok(eng, "10.5 % 3", 1.5);
        expect_ok(eng, "-7 % 3", -1.0);
    });

    add_test("power_right_associative", [] {
        ccalc::CalculatorEngine eng;
        expect_ok(eng, "2^3^2", 512.0);
        expect_ok(eng, "(2^3)^2", 64.0);
        expect_ok(eng, "2^0", 1.0);
    });

    add_test("unary_plus_minus_and_power_precedence", [] {
        ccalc::CalculatorEngine eng;
        expect_ok(eng, "-3 + 5", 2.0);
        expect_ok(eng, "--5", 5.0);
        expect_ok(eng, "+-5", -5.0);
        expect_ok(eng, "-2^2", -4.0);
        expect_ok(eng, "(-2)^2", 4.0);
        expect_ok(eng, "2^-2", 0.25);
    });

    add_test("factorial_and_nested_postfix", [] {
        ccalc::CalculatorEngine eng;
        expect_ok(eng, "0!", 1.0);
        expect_ok(eng, "1!", 1.0);
        expect_ok(eng, "5!", 120.0);
        expect_ok(eng, "10!", 3628800.0);
        expect_ok(eng, "3!!", 720.0);
        expect_ok(eng, "2^3!", 64.0);
        expect_ok(eng, "(2+1)!", 6.0);
    });

    // 7-9: Implicit Multiplication & Constants
    add_test("implicit_multiplication_patterns", [] {
        ccalc::CalculatorEngine eng;
        expect_ok(eng, "2pi", 2.0 * std::numbers::pi);
        expect_ok(eng, "2(3+4)", 14.0);
        expect_ok(eng, "(1+2)(3+4)", 21.0);
        expect_ok(eng, "(1+2)3", 9.0);
        expect_ok(eng, "2sin(30)", 1.0);
        expect_ok(eng, "3!2", 12.0);
        expect_ok(eng, "sin(30)cos(60)", 0.25);
    });

    add_test("constants_pi_e_ans_and_case_insensitivity", [] {
        ccalc::CalculatorEngine eng;
        expect_ok(eng, "PI", std::numbers::pi);
        expect_ok(eng, "e", std::numbers::e);
        expect_ok(eng, "2*E", 2.0 * std::numbers::e);
        eng.press_digit(7);
        eng.evaluate();
        expect_ok(eng, "ans * 3 + 1", 22.0);
    });

    add_test("scientific_notation_literals", [] {
        ccalc::CalculatorEngine eng;
        expect_ok(eng, "1e3 + 2.5e-1", 1000.25);
        expect_ok(eng, "2E+2 * 3", 600.0);
    });

    // 10-13: Trig & Scientific Functions
    add_test("trig_degrees_and_landmarks", [] {
        ccalc::CalculatorEngine eng;
        eng.set_angle_mode(ccalc::AngleMode::Degrees);
        expect_ok(eng, "sin(30) + cos(60)", 1.0);
        expect_ok(eng, "sin(0)", 0.0);
        expect_ok(eng, "sin(180)", 0.0);
        expect_ok(eng, "cos(90)", 0.0);
        expect_ok(eng, "tan(45)", 1.0);
        expect_ok(eng, "tan(180)", 0.0);
    });

    add_test("trig_radians_mode", [] {
        ccalc::CalculatorEngine eng;
        eng.set_angle_mode(ccalc::AngleMode::Radians);
        expect_ok(eng, "sin(pi/2)", 1.0);
        expect_ok(eng, "cos(pi)", -1.0);
        expect_ok(eng, "tan(pi/4)", 1.0);
    });

    add_test("inverse_trig_deg_and_rad", [] {
        ccalc::CalculatorEngine eng;
        eng.set_angle_mode(ccalc::AngleMode::Degrees);
        expect_ok(eng, "asin(0.5)", 30.0);
        expect_ok(eng, "acos(0.5)", 60.0);
        expect_ok(eng, "atan(1)", 45.0);

        eng.set_angle_mode(ccalc::AngleMode::Radians);
        expect_ok(eng, "asin(1)", std::numbers::pi * 0.5);
        expect_ok(eng, "acos(0)", std::numbers::pi * 0.5);
        expect_ok(eng, "atan(1)", std::numbers::pi * 0.25);
    });

    add_test("roots_logs_abs_exp", [] {
        ccalc::CalculatorEngine eng;
        expect_ok(eng, "sqrt(81)", 9.0);
        expect_ok(eng, "cbrt(-27)", -3.0);
        expect_ok(eng, "ln(e^3)", 3.0);
        expect_ok(eng, "log(1000)", 3.0);
        expect_ok(eng, "abs(-42.5)", 42.5);
        expect_ok(eng, "exp(0)", 1.0);
        expect_ok(eng, "exp(1)", std::numbers::e);
    });

    // 14-18: Clean Formatting & Error States
    add_test("formatting_no_negative_zero_or_trailing_zeros", [] {
        CHECK_EQ(ccalc::CalculatorEngine::format_number(-0.0), std::string("0"));
        CHECK_EQ(ccalc::CalculatorEngine::format_number(42.0), std::string("42"));
        CHECK_EQ(ccalc::CalculatorEngine::format_number(3.5000), std::string("3.5"));

        ccalc::CalculatorEngine eng;
        const auto res = eng.evaluate_expression("-1 * 0");
        CHECK_TRUE(res.ok);
        CHECK_EQ(res.formatted, std::string("0"));
        CHECK_EQ(eng.evaluate_expression("0.1 + 0.2").formatted, std::string("0.3"));
    });

    add_test("division_and_modulo_by_zero_errors", [] {
        ccalc::CalculatorEngine eng;
        expect_err(eng, "10 / 0", ccalc::ErrorCode::DivisionByZero);
        expect_err(eng, "10 % 0", ccalc::ErrorCode::DivisionByZero);
        expect_err(eng, "0^-1", ccalc::ErrorCode::DivisionByZero);
    });

    add_test("domain_errors", [] {
        ccalc::CalculatorEngine eng;
        expect_err(eng, "sqrt(-4)", ccalc::ErrorCode::Domain);
        expect_err(eng, "ln(0)", ccalc::ErrorCode::Domain);
        expect_err(eng, "ln(-5)", ccalc::ErrorCode::Domain);
        expect_err(eng, "log(0)", ccalc::ErrorCode::Domain);
        expect_err(eng, "log(-1)", ccalc::ErrorCode::Domain);
        expect_err(eng, "asin(1.1)", ccalc::ErrorCode::Domain);
        expect_err(eng, "acos(-1.1)", ccalc::ErrorCode::Domain);
        expect_err(eng, "(-1)!", ccalc::ErrorCode::Domain);
        expect_err(eng, "2.5!", ccalc::ErrorCode::Domain);
        expect_err(eng, "(-1)^0.5", ccalc::ErrorCode::Domain);
        eng.set_angle_mode(ccalc::AngleMode::Degrees);
        expect_err(eng, "tan(90)", ccalc::ErrorCode::Domain);
    });

    add_test("overflow_errors", [] {
        ccalc::CalculatorEngine eng;
        expect_err(eng, "171!", ccalc::ErrorCode::Overflow);
        expect_err(eng, "exp(1000)", ccalc::ErrorCode::Overflow);
        expect_err(eng, "1e308 * 10", ccalc::ErrorCode::Overflow);
    });

    add_test("syntax_errors", [] {
        ccalc::CalculatorEngine eng;
        expect_err(eng, "", ccalc::ErrorCode::Syntax);
        expect_err(eng, "()", ccalc::ErrorCode::Syntax);
        expect_err(eng, "sin()", ccalc::ErrorCode::Syntax);
        expect_err(eng, "sin 30", ccalc::ErrorCode::Syntax);
        expect_err(eng, "2 + * 3", ccalc::ErrorCode::Syntax);
        expect_err(eng, "(2 + 3", ccalc::ErrorCode::Syntax);
        expect_err(eng, "2 + 3)", ccalc::ErrorCode::Syntax);
        expect_err(eng, "2 3", ccalc::ErrorCode::Syntax);
        expect_err(eng, "unknown(5)", ccalc::ErrorCode::Syntax);
        expect_err(eng, "1.2.3", ccalc::ErrorCode::Syntax);
        expect_err(eng, "2 @ 3", ccalc::ErrorCode::Syntax);
    });

    // 19-28: Keypad State Machine
    add_test("keypad_digits_leading_zero_and_decimal", [] {
        ccalc::CalculatorEngine eng;
        CHECK_EQ(eng.display(), std::string("0"));
        eng.press_digit(0);
        eng.press_digit(0);
        CHECK_EQ(eng.display(), std::string("0"));
        eng.press_digit(5);
        CHECK_EQ(eng.display(), std::string("5"));
        eng.press_decimal();
        eng.press_decimal();  // duplicate decimal ignored
        eng.press_digit(2);
        CHECK_EQ(eng.display(), std::string("5.2"));
    });

    add_test("keypad_operator_replacement_and_negative_exponent", [] {
        ccalc::CalculatorEngine eng;
        eng.press_digit(2);
        eng.press_operator('+');
        eng.press_operator('*');
        CHECK_EQ(eng.display(), std::string("2*"));
        eng.press_operator('^');
        eng.press_operator('-');
        eng.press_digit(2);
        const auto res = eng.evaluate();
        CHECK_TRUE(res.ok);
        CHECK_NEAR(res.value, 0.25, 1e-12);
    });

    add_test("keypad_just_evaluated_continuation_vs_reset", [] {
        ccalc::CalculatorEngine eng;
        eng.press_digit(4);
        eng.press_operator('+');
        eng.press_digit(5);
        eng.evaluate();
        CHECK_EQ(eng.display(), std::string("9"));

        // Operator continues from previous result
        eng.press_operator('*');
        eng.press_digit(2);
        eng.evaluate();
        CHECK_EQ(eng.display(), std::string("18"));

        // Next digit starts fresh expression
        eng.press_digit(7);
        CHECK_EQ(eng.display(), std::string("7"));
    });

    add_test("keypad_functions_and_tokens", [] {
        ccalc::CalculatorEngine eng;
        eng.press_function("sin");
        eng.press_digit(3);
        eng.press_digit(0);
        eng.append_token(")");
        const auto res = eng.evaluate();
        CHECK_TRUE(res.ok);
        CHECK_NEAR(res.value, 0.5, 1e-12);
    });

    add_test("keypad_euler_constant_after_digit", [] {
        ccalc::CalculatorEngine eng;
        eng.press_digit(2);
        eng.append_token("e");
        eng.press_operator('+');
        eng.press_digit(1);
        const auto res = eng.evaluate();
        CHECK_TRUE(res.ok);
        CHECK_NEAR(res.value, 2.0 * std::numbers::e + 1.0, 1e-12);
    });

    add_test("keypad_backspace_clear_and_clear_entry", [] {
        ccalc::CalculatorEngine eng;
        eng.press_digit(1);
        eng.press_digit(2);
        eng.press_operator('+');
        eng.press_digit(3);
        eng.press_digit(4);
        eng.backspace();
        CHECK_EQ(eng.display(), std::string("12+3"));
        eng.press_digit(5);
        eng.clear_entry();
        CHECK_EQ(eng.display(), std::string("12+"));
        eng.clear();
        CHECK_EQ(eng.display(), std::string("0"));
    });

    add_test("keypad_toggle_sign", [] {
        ccalc::CalculatorEngine eng;
        eng.toggle_sign();
        CHECK_EQ(eng.display(), std::string("0"));  // never -0
        eng.press_digit(5);
        eng.toggle_sign();
        CHECK_EQ(eng.display(), std::string("-5"));
        eng.toggle_sign();
        CHECK_EQ(eng.display(), std::string("5"));
        eng.press_operator('+');
        eng.press_digit(3);
        eng.toggle_sign();
        CHECK_EQ(eng.display(), std::string("5+(-3)"));
        const auto res = eng.evaluate();
        CHECK_TRUE(res.ok);
        CHECK_NEAR(res.value, 2.0, 1e-12);

        eng.clear();
        eng.append_token("sin(-30)");
        eng.toggle_sign();
        CHECK_EQ(eng.display(), std::string("sin(30)"));
        const auto trig_res = eng.evaluate();
        CHECK_TRUE(trig_res.ok);
        CHECK_NEAR(trig_res.value, 0.5, 1e-12);

        eng.clear();
        eng.append_token("2(-3)");
        eng.toggle_sign();
        CHECK_EQ(eng.display(), std::string("2(3)"));
        CHECK_NEAR(eng.evaluate().value, 6.0, 1e-12);
    });

    add_test("keypad_error_state_and_auto_recovery", [] {
        ccalc::CalculatorEngine eng;
        eng.press_digit(8);
        eng.press_operator('/');
        eng.press_digit(0);
        const auto err = eng.evaluate();
        CHECK_TRUE(!err.ok);
        CHECK_TRUE(eng.has_error());

        // Operators stay blocked while in error state
        eng.press_operator('+');
        CHECK_TRUE(eng.has_error());

        // Next digit automatically recovers cleanly
        eng.press_digit(9);
        CHECK_TRUE(!eng.has_error());
        CHECK_EQ(eng.display(), std::string("9"));
    });

    // 29-31: Memory Registers, Angle Mode & History Tape
    add_test("memory_registers_mc_mr_mplus_mminus", [] {
        ccalc::CalculatorEngine eng;
        CHECK_TRUE(!eng.has_memory());
        eng.press_digit(1);
        eng.press_digit(0);
        CHECK_TRUE(eng.memory_add());
        CHECK_TRUE(eng.has_memory());
        CHECK_NEAR(eng.memory_value(), 10.0, 1e-12);

        eng.clear();
        eng.press_digit(3);
        CHECK_TRUE(eng.memory_subtract());
        CHECK_NEAR(eng.memory_value(), 7.0, 1e-12);

        eng.clear();
        eng.press_digit(2);
        eng.press_operator('*');
        eng.memory_recall();
        const auto res = eng.evaluate();
        CHECK_TRUE(res.ok);
        CHECK_NEAR(res.value, 14.0, 1e-12);

        eng.memory_clear();
        CHECK_TRUE(!eng.has_memory());
        CHECK_NEAR(eng.memory_value(), 0.0, 1e-12);
    });

    add_test("angle_mode_toggle", [] {
        ccalc::CalculatorEngine eng;
        CHECK_TRUE(eng.angle_mode() == ccalc::AngleMode::Degrees);
        eng.toggle_angle_mode();
        CHECK_TRUE(eng.angle_mode() == ccalc::AngleMode::Radians);
        eng.toggle_angle_mode();
        CHECK_TRUE(eng.angle_mode() == ccalc::AngleMode::Degrees);
    });

    add_test("history_tape_and_recall", [] {
        ccalc::CalculatorEngine eng;
        eng.append_token("2+3");
        eng.evaluate();
        eng.append_token("4*5");
        eng.evaluate();

        CHECK_EQ(eng.history().size(), static_cast<std::size_t>(2));
        CHECK_EQ(eng.history()[0].expression, std::string("2+3"));
        CHECK_EQ(eng.history()[0].result_text, std::string("5"));
        CHECK_EQ(eng.history()[1].expression, std::string("4*5"));
        CHECK_EQ(eng.history()[1].result_text, std::string("20"));

        CHECK_TRUE(eng.recall_history(0, false));
        CHECK_EQ(eng.display(), std::string("5"));
        CHECK_TRUE(eng.recall_history(1, true));
        CHECK_EQ(eng.display(), std::string("4*5"));
        CHECK_TRUE(!eng.recall_history(99, false));

        eng.clear_history();
        CHECK_EQ(eng.history().size(), static_cast<std::size_t>(0));
    });

    add_test("engine_self_check_passes", [] {
        std::string report;
        CHECK_TRUE(ccalc::CalculatorEngine::run_self_check(&report));
    });

    add_test("keypad_clear_preserves_history_and_memory", [] {
        ccalc::CalculatorEngine eng;
        eng.press_digit(6);
        eng.memory_add();
        eng.press_operator('+');
        eng.press_digit(4);
        eng.evaluate();
        CHECK_EQ(eng.display(), std::string("10"));
        eng.clear();
        CHECK_EQ(eng.display(), std::string("0"));
        CHECK_TRUE(eng.has_memory());
        CHECK_NEAR(eng.memory_value(), 6.0, 1e-12);
        CHECK_EQ(eng.history().size(), static_cast<std::size_t>(2));
    });

    add_test("keypad_decimal_after_operator_and_paren", [] {
        ccalc::CalculatorEngine eng;
        eng.press_decimal();
        eng.press_digit(5);
        eng.press_operator('+');
        eng.press_decimal();
        eng.press_digit(2);
        eng.press_digit(5);
        const auto res = eng.evaluate();
        CHECK_TRUE(res.ok);
        CHECK_NEAR(res.value, 0.75, 1e-12);
    });

    int passed = 0;
    int failed = 0;
    for (const auto& t : tests) {
        try {
            t.fn();
            ++passed;
            std::cout << "[PASS] " << t.name << "\n";
        } catch (const std::exception& ex) {
            ++failed;
            std::cerr << "[FAIL] " << t.name << ": " << ex.what() << "\n";
        }
    }

    std::cout << "Summary: " << passed << " passed, " << failed << " failed (total "
              << tests.size() << ")\n";
    return failed == 0 ? 0 : 1;
}
