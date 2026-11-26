#include "ccalc/engine.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <numbers>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace ccalc {
namespace {

enum class TokenKind {
    Number,
    Identifier,
    Plus,
    Minus,
    Multiply,
    Divide,
    Modulo,
    Power,
    Factorial,
    LParen,
    RParen,
    End
};

struct Token {
    TokenKind kind = TokenKind::End;
    std::string text;
    double number_value = 0.0;
};

struct ParseError : std::runtime_error {
    ErrorCode code;
    ParseError(ErrorCode c, const std::string& msg) : std::runtime_error(msg), code(c) {}
};

std::string to_lower_ascii(std::string_view sv) {
    std::string out(sv);
    for (char& ch : out) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return out;
}

bool is_ident_start(char ch) {
    return std::isalpha(static_cast<unsigned char>(ch)) != 0 || ch == '_';
}

bool is_ident_char(char ch) {
    return std::isalnum(static_cast<unsigned char>(ch)) != 0 || ch == '_';
}

bool is_digit_char(char ch) {
    return std::isdigit(static_cast<unsigned char>(ch)) != 0;
}

bool is_binary_op_char(char ch) {
    return ch == '+' || ch == '-' || ch == '*' || ch == '/' || ch == '%' || ch == '^';
}

double normalize_zero(double v) {
    return (v == 0.0) ? 0.0 : v;
}

std::vector<Token> tokenize(std::string_view expr) {
    std::vector<Token> tokens;
    std::size_t i = 0;
    const std::size_t n = expr.size();

    while (i < n) {
        const char ch = expr[i];
        if (std::isspace(static_cast<unsigned char>(ch)) != 0) {
            ++i;
            continue;
        }

        if (is_digit_char(ch) || ch == '.') {
            const std::size_t start = i;
            bool seen_dot = false;
            bool seen_digit = false;

            while (i < n) {
                if (is_digit_char(expr[i])) {
                    seen_digit = true;
                    ++i;
                } else if (expr[i] == '.') {
                    if (seen_dot) {
                        throw ParseError(ErrorCode::Syntax, "Invalid number format");
                    }
                    seen_dot = true;
                    ++i;
                } else {
                    break;
                }
            }

            if (!seen_digit) {
                throw ParseError(ErrorCode::Syntax, "Invalid decimal point");
            }

            // Optional scientific exponent only when followed by an actual digit
            // (so `2e` or `2e+...` without exponent digits doesn't steal Euler's `e` unless unambiguous).
            if (i < n && (expr[i] == 'e' || expr[i] == 'E')) {
                std::size_t exp_pos = i + 1;
                if (exp_pos < n && (expr[exp_pos] == '+' || expr[exp_pos] == '-')) {
                    ++exp_pos;
                }
                if (exp_pos < n && is_digit_char(expr[exp_pos])) {
                    i = exp_pos;
                    while (i < n && is_digit_char(expr[i])) {
                        ++i;
                    }
                }
            }

            const std::string num_str(expr.substr(start, i - start));
            char* end_ptr = nullptr;
            const double val = std::strtod(num_str.c_str(), &end_ptr);
            if (end_ptr != num_str.c_str() + num_str.size()) {
                throw ParseError(ErrorCode::Syntax, "Invalid number '" + num_str + "'");
            }
            if (!std::isfinite(val)) {
                throw ParseError(ErrorCode::Overflow, "Numeric literal overflow");
            }
            tokens.push_back(Token{TokenKind::Number, num_str, normalize_zero(val)});
            continue;
        }

        if (is_ident_start(ch)) {
            const std::size_t start = i;
            while (i < n && is_ident_char(expr[i])) {
                ++i;
            }
            tokens.push_back(Token{TokenKind::Identifier, to_lower_ascii(expr.substr(start, i - start)), 0.0});
            continue;
        }

        ++i;
        switch (ch) {
            case '+': tokens.push_back(Token{TokenKind::Plus, "+", 0.0}); break;
            case '-': tokens.push_back(Token{TokenKind::Minus, "-", 0.0}); break;
            case '*': tokens.push_back(Token{TokenKind::Multiply, "*", 0.0}); break;
            case '/': tokens.push_back(Token{TokenKind::Divide, "/", 0.0}); break;
            case '%': tokens.push_back(Token{TokenKind::Modulo, "%", 0.0}); break;
            case '^': tokens.push_back(Token{TokenKind::Power, "^", 0.0}); break;
            case '!': tokens.push_back(Token{TokenKind::Factorial, "!", 0.0}); break;
            case '(': tokens.push_back(Token{TokenKind::LParen, "(", 0.0}); break;
            case ')': tokens.push_back(Token{TokenKind::RParen, ")", 0.0}); break;
            default:
                throw ParseError(ErrorCode::Syntax, std::string("Unexpected character '") + ch + "'");
        }
    }

    tokens.push_back(Token{TokenKind::End, "", 0.0});
    return tokens;
}

class Parser {
public:
    Parser(std::vector<Token> tokens, AngleMode angle_mode, double ans)
        : tokens_(std::move(tokens)), angle_mode_(angle_mode), ans_(ans) {}

    double parse() {
        if (peek().kind == TokenKind::End) {
            throw ParseError(ErrorCode::Syntax, "Empty expression");
        }
        const double value = parse_additive();
        if (peek().kind != TokenKind::End) {
            if (peek().kind == TokenKind::RParen) {
                throw ParseError(ErrorCode::Syntax, "Unexpected ')'");
            }
            if (peek().kind == TokenKind::Number) {
                throw ParseError(ErrorCode::Syntax, "Unexpected number '" + peek().text + "'");
            }
            throw ParseError(ErrorCode::Syntax, "Unexpected token '" + peek().text + "'");
        }
        return check_finite(normalize_zero(value));
    }

private:
    const Token& peek() const {
        return tokens_[pos_];
    }

    const Token& advance() {
        const Token& tok = tokens_[pos_];
        if (pos_ + 1 < tokens_.size()) {
            ++pos_;
        }
        return tok;
    }

    static double check_finite(double v) {
        if (std::isnan(v)) {
            throw ParseError(ErrorCode::Domain, "Domain error");
        }
        if (!std::isfinite(v)) {
            throw ParseError(ErrorCode::Overflow, "Overflow");
        }
        return normalize_zero(v);
    }

    double parse_additive() {
        double lhs = parse_multiplicative();
        while (peek().kind == TokenKind::Plus || peek().kind == TokenKind::Minus) {
            const TokenKind op = advance().kind;
            const double rhs = parse_multiplicative();
            lhs = check_finite(op == TokenKind::Plus ? (lhs + rhs) : (lhs - rhs));
        }
        return lhs;
    }

    bool can_start_implicit_factor() const {
        const TokenKind next = peek().kind;
        if (next == TokenKind::LParen || next == TokenKind::Identifier) {
            return true;
        }
        // Allow `(1+2)3` or `pi 2` or `3!2`, while rejecting `2 3` as a syntax error.
        if (next == TokenKind::Number && last_ended_implicit_lhs_) {
            return true;
        }
        return false;
    }

    double parse_multiplicative() {
        double lhs = parse_unary();
        while (true) {
            const TokenKind next = peek().kind;
            if (next == TokenKind::Multiply || next == TokenKind::Divide || next == TokenKind::Modulo) {
                advance();
                const double rhs = parse_unary();
                if (next == TokenKind::Multiply) {
                    lhs = check_finite(lhs * rhs);
                } else if (next == TokenKind::Divide) {
                    if (rhs == 0.0) {
                        throw ParseError(ErrorCode::DivisionByZero, "Division by zero");
                    }
                    lhs = check_finite(lhs / rhs);
                } else {
                    if (rhs == 0.0) {
                        throw ParseError(ErrorCode::DivisionByZero, "Modulo by zero");
                    }
                    lhs = check_finite(std::fmod(lhs, rhs));
                }
            } else if (can_start_implicit_factor()) {
                const double rhs = parse_unary();
                lhs = check_finite(lhs * rhs);
            } else {
                break;
            }
        }
        return lhs;
    }

    double parse_unary() {
        if (peek().kind == TokenKind::Plus) {
            advance();
            return parse_unary();
        }
        if (peek().kind == TokenKind::Minus) {
            advance();
            return normalize_zero(-parse_unary());
        }
        return parse_power();
    }

    double parse_power() {
        const double base = parse_postfix();
        if (peek().kind == TokenKind::Power) {
            advance();
            const double exponent = parse_unary();
            if (base == 0.0 && exponent < 0.0) {
                throw ParseError(ErrorCode::DivisionByZero, "Division by zero");
            }
            const double result = std::pow(base, exponent);
            if (std::isnan(result)) {
                throw ParseError(ErrorCode::Domain, "Domain error");
            }
            if (!std::isfinite(result)) {
                throw ParseError(ErrorCode::Overflow, "Overflow");
            }
            last_ended_implicit_lhs_ = false;
            return normalize_zero(result);
        }
        return base;
    }

    double parse_postfix() {
        double val = parse_primary();
        while (peek().kind == TokenKind::Factorial) {
            advance();
            val = compute_factorial(val);
            last_ended_implicit_lhs_ = true;
        }
        return val;
    }

    static double compute_factorial(double val) {
        if (!std::isfinite(val) || val < 0.0 || std::floor(val) != val) {
            throw ParseError(ErrorCode::Domain, "Factorial requires non-negative integer");
        }
        if (val > 170.0) {
            throw ParseError(ErrorCode::Overflow, "Factorial overflow");
        }
        const int n = static_cast<int>(val);
        double result = 1.0;
        for (int i = 2; i <= n; ++i) {
            result *= static_cast<double>(i);
        }
        return result;
    }

    double parse_primary() {
        const Token& tok = peek();
        if (tok.kind == TokenKind::Number) {
            advance();
            last_ended_implicit_lhs_ = false;
            return tok.number_value;
        }

        if (tok.kind == TokenKind::LParen) {
            advance();
            if (peek().kind == TokenKind::RParen) {
                throw ParseError(ErrorCode::Syntax, "Empty parentheses");
            }
            const double inner = parse_additive();
            if (peek().kind != TokenKind::RParen) {
                throw ParseError(ErrorCode::Syntax, "Missing ')'");
            }
            advance();
            last_ended_implicit_lhs_ = true;
            return inner;
        }

        if (tok.kind == TokenKind::Identifier) {
            const std::string name = advance().text;
            if (name == "pi") {
                last_ended_implicit_lhs_ = true;
                return std::numbers::pi;
            }
            if (name == "e") {
                last_ended_implicit_lhs_ = true;
                return std::numbers::e;
            }
            if (name == "ans") {
                last_ended_implicit_lhs_ = true;
                return normalize_zero(ans_);
            }

            if (peek().kind != TokenKind::LParen) {
                if (is_known_function(name)) {
                    throw ParseError(ErrorCode::Syntax, "Expected '(' after '" + name + "'");
                }
                throw ParseError(ErrorCode::Syntax, "Unknown identifier '" + name + "'");
            }

            advance();  // consume '('
            if (peek().kind == TokenKind::RParen) {
                throw ParseError(ErrorCode::Syntax, "Expected argument for '" + name + "'");
            }
            const double arg = parse_additive();
            if (peek().kind != TokenKind::RParen) {
                throw ParseError(ErrorCode::Syntax, "Missing ')' after '" + name + "'");
            }
            advance();  // consume ')'
            last_ended_implicit_lhs_ = true;
            return evaluate_function(name, arg);
        }

        if (tok.kind == TokenKind::End) {
            throw ParseError(ErrorCode::Syntax, "Unexpected end of expression");
        }
        throw ParseError(ErrorCode::Syntax, "Unexpected token '" + tok.text + "'");
    }

    static bool is_known_function(const std::string& name) {
        return name == "sin" || name == "cos" || name == "tan" ||
               name == "asin" || name == "acos" || name == "atan" ||
               name == "sqrt" || name == "cbrt" || name == "ln" ||
               name == "log" || name == "abs" || name == "exp";
    }

    double to_radians(double angle) const {
        return angle_mode_ == AngleMode::Degrees ? (angle * (std::numbers::pi / 180.0)) : angle;
    }

    double from_radians(double rad) const {
        return angle_mode_ == AngleMode::Degrees ? (rad * (180.0 / std::numbers::pi)) : rad;
    }

    double evaluate_function(const std::string& name, double arg) const {
        if (name == "sin") {
            if (angle_mode_ == AngleMode::Degrees) {
                const double mod180 = std::fmod(arg, 180.0);
                if (mod180 == 0.0) {
                    return 0.0;
                }
            }
            return check_finite(std::sin(to_radians(arg)));
        }
        if (name == "cos") {
            if (angle_mode_ == AngleMode::Degrees) {
                const double mod180 = std::fmod(std::abs(arg), 180.0);
                if (mod180 == 90.0) {
                    return 0.0;
                }
            }
            return check_finite(std::cos(to_radians(arg)));
        }
        if (name == "tan") {
            if (angle_mode_ == AngleMode::Degrees) {
                const double mod180 = std::fmod(std::abs(arg), 180.0);
                if (mod180 == 90.0) {
                    throw ParseError(ErrorCode::Domain, "Tangent undefined");
                }
                if (std::fmod(arg, 180.0) == 0.0) {
                    return 0.0;
                }
            }
            return check_finite(std::tan(to_radians(arg)));
        }
        if (name == "asin") {
            if (arg < -1.0 || arg > 1.0) {
                throw ParseError(ErrorCode::Domain, "asin domain [-1, 1]");
            }
            return check_finite(from_radians(std::asin(arg)));
        }
        if (name == "acos") {
            if (arg < -1.0 || arg > 1.0) {
                throw ParseError(ErrorCode::Domain, "acos domain [-1, 1]");
            }
            return check_finite(from_radians(std::acos(arg)));
        }
        if (name == "atan") {
            return check_finite(from_radians(std::atan(arg)));
        }
        if (name == "sqrt") {
            if (arg < 0.0) {
                throw ParseError(ErrorCode::Domain, "sqrt domain x >= 0");
            }
            return check_finite(std::sqrt(arg));
        }
        if (name == "cbrt") {
            return check_finite(std::cbrt(arg));
        }
        if (name == "ln") {
            if (arg <= 0.0) {
                throw ParseError(ErrorCode::Domain, "ln domain x > 0");
            }
            return check_finite(std::log(arg));
        }
        if (name == "log") {
            if (arg <= 0.0) {
                throw ParseError(ErrorCode::Domain, "log domain x > 0");
            }
            return check_finite(std::log10(arg));
        }
        if (name == "abs") {
            return check_finite(std::fabs(arg));
        }
        if (name == "exp") {
            return check_finite(std::exp(arg));
        }
        throw ParseError(ErrorCode::Syntax, "Unknown function '" + name + "'");
    }

    std::vector<Token> tokens_;
    std::size_t pos_ = 0;
    AngleMode angle_mode_;
    double ans_;
    bool last_ended_implicit_lhs_ = false;
};

}  // namespace

std::string CalculatorEngine::format_number(double val) {
    if (!std::isfinite(val)) {
        return std::isnan(val) ? "Domain error" : "Overflow";
    }
    val = normalize_zero(val);
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.12g", val);
    std::string result(buf);
    if (result == "-0") {
        return "0";
    }
    return result;
}

EvalResult CalculatorEngine::evaluate_expression(std::string_view expr) const {
    EvalResult res;
    try {
        auto tokens = tokenize(expr);
        Parser parser(std::move(tokens), angle_mode_, ans_);
        const double value = parser.parse();
        res.ok = true;
        res.value = value;
        res.formatted = format_number(value);
        res.error = ErrorCode::None;
    } catch (const ParseError& err) {
        res.ok = false;
        res.error = err.code;
        res.error_message = err.what();
    }
    return res;
}

void CalculatorEngine::clear_error_if_needed() {
    if (has_error_) {
        has_error_ = false;
        error_code_ = ErrorCode::None;
        error_message_.clear();
        expression_.clear();
        just_evaluated_ = false;
    }
}

void CalculatorEngine::press_digit(int digit) {
    if (digit < 0 || digit > 9) {
        return;
    }
    clear_error_if_needed();
    if (just_evaluated_) {
        expression_.clear();
        just_evaluated_ = false;
    }

    const char ch = static_cast<char>('0' + digit);
    if (expression_ == "0") {
        expression_ = ch;
        return;
    }

    // Replace isolated leading zero after an operator or '(' (e.g., `2+0` + `5` -> `2+5`).
    if (expression_.size() >= 2 && expression_.back() == '0') {
        const char prev = expression_[expression_.size() - 2];
        if (is_binary_op_char(prev) || prev == '(') {
            expression_.back() = ch;
            return;
        }
    }

    expression_.push_back(ch);
}

void CalculatorEngine::press_decimal() {
    clear_error_if_needed();
    if (just_evaluated_) {
        expression_.clear();
        just_evaluated_ = false;
    }

    if (expression_.empty()) {
        expression_ = "0.";
        return;
    }

    const char back = expression_.back();
    if (is_binary_op_char(back) || back == '(') {
        expression_ += "0.";
        return;
    }

    if (!is_digit_char(back) && back != '.') {
        // After ')' or '!' or constant, start implicit factor `0.`
        expression_ += "*0.";
        return;
    }

    // Check whether the current trailing number already contains a decimal point.
    std::size_t i = expression_.size();
    while (i > 0 && (is_digit_char(expression_[i - 1]) || expression_[i - 1] == '.')) {
        --i;
        if (expression_[i] == '.') {
            return;
        }
    }
    expression_.push_back('.');
}

void CalculatorEngine::press_operator(char op) {
    if (!is_binary_op_char(op)) {
        return;
    }
    if (has_error_) {
        return;
    }
    just_evaluated_ = false;

    if (expression_.empty()) {
        if (op == '-') {
            expression_ = "-";
        } else {
            expression_ = std::string("0") + op;
        }
        return;
    }

    const char back = expression_.back();
    if (back == '(') {
        if (op == '-' || op == '+') {
            expression_.push_back(op);
        }
        return;
    }

    if (is_binary_op_char(back)) {
        // Allow unary minus after '^', '*', '/', '%' (e.g., `2^-3`, `4*-2`).
        if (op == '-' && back != '+' && back != '-') {
            expression_.push_back('-');
            return;
        }
        // If there is already a stacked unary minus (e.g., `2^-`), do not clobber the base operator.
        if (expression_.size() >= 2 && is_binary_op_char(expression_[expression_.size() - 2])) {
            if (op != '-') {
                expression_.pop_back();
                expression_.back() = op;
            }
            return;
        }
        // Single leading unary '-' stays if another '-' is pressed, or wait: replace with non-unary op?
        if (expression_.size() == 1 && back == '-') {
            if (op == '+') {
                expression_.clear();
            }
            return;
        }
        expression_.back() = op;
        return;
    }

    expression_.push_back(op);
}

void CalculatorEngine::press_function(std::string_view fn) {
    if (fn.empty()) {
        return;
    }
    clear_error_if_needed();
    if (just_evaluated_) {
        expression_.clear();
        just_evaluated_ = false;
    }
    expression_ += to_lower_ascii(fn);
    expression_.push_back('(');
}

void CalculatorEngine::append_token(std::string_view token) {
    if (token.empty()) {
        return;
    }

    const bool is_postfix_only = (token == "!" || token == ")");
    if (has_error_) {
        if (is_postfix_only) {
            return;
        }
        clear_error_if_needed();
    }

    if (just_evaluated_) {
        if (!is_postfix_only && !(token.size() == 1 && is_binary_op_char(token[0]))) {
            expression_.clear();
        }
        just_evaluated_ = false;
    }

    // Avoid ambiguity between Euler's constant `e` and scientific notation when preceded by digits.
    if ((token == "e" || token == "E") && !expression_.empty() &&
        (is_digit_char(expression_.back()) || expression_.back() == '.')) {
        expression_ += "*e";
        return;
    }

    expression_.append(token);
}

EvalResult CalculatorEngine::evaluate() {
    if (has_error_) {
        EvalResult err;
        err.ok = false;
        err.error = error_code_;
        err.error_message = error_message_;
        return err;
    }

    const std::string target = expression_.empty() ? "0" : expression_;
    EvalResult res = evaluate_expression(target);
    if (!res.ok) {
        has_error_ = true;
        error_code_ = res.error;
        error_message_ = res.error_message;
        just_evaluated_ = false;
        return res;
    }

    ans_ = res.value;
    if (!expression_.empty()) {
        last_expression_ = expression_ + " =";
        push_history(expression_, res.formatted, res.value);
    } else {
        last_expression_.clear();
    }
    expression_ = res.formatted;
    just_evaluated_ = true;
    return res;
}

void CalculatorEngine::clear() {
    expression_.clear();
    last_expression_.clear();
    has_error_ = false;
    error_code_ = ErrorCode::None;
    error_message_.clear();
    just_evaluated_ = false;
}

void CalculatorEngine::clear_entry() {
    if (has_error_ || just_evaluated_ || expression_.empty()) {
        clear();
        return;
    }

    // Strip a trailing number or identifier token; otherwise remove one trailing symbol.
    std::size_t i = expression_.size();
    if (is_digit_char(expression_[i - 1]) || expression_[i - 1] == '.') {
        while (i > 0 && (is_digit_char(expression_[i - 1]) || expression_[i - 1] == '.')) {
            --i;
        }
        expression_.erase(i);
        return;
    }
    if (is_ident_char(expression_[i - 1])) {
        while (i > 0 && is_ident_char(expression_[i - 1])) {
            --i;
        }
        expression_.erase(i);
        return;
    }
    expression_.pop_back();
}

void CalculatorEngine::backspace() {
    if (has_error_) {
        clear();
        return;
    }
    if (expression_.empty()) {
        just_evaluated_ = false;
        return;
    }
    just_evaluated_ = false;
    expression_.pop_back();
}

void CalculatorEngine::toggle_sign() {
    if (has_error_) {
        return;
    }
    if (expression_.empty()) {
        return;
    }
    if (just_evaluated_) {
        if (ans_ == 0.0) {
            return;
        }
        ans_ = normalize_zero(-ans_);
        expression_ = format_number(ans_);
        return;
    }

    // Unwrap trailing `(-X)` -> `X`, preserving `(` when it belongs to a function call or implicit multiplication.
    if (expression_.back() == ')') {
        const std::size_t open = expression_.rfind("(-");
        if (open != std::string::npos) {
            const std::string inner = expression_.substr(open + 2, expression_.size() - open - 3);
            if (inner.find('(') == std::string::npos && inner.find(')') == std::string::npos) {
                const bool preserve_parens =
                    open > 0 && (is_ident_char(expression_[open - 1]) || expression_[open - 1] == ')');
                const std::string replacement = preserve_parens ? ("(" + inner + ")") : inner;
                expression_.replace(open, expression_.size() - open, replacement);
                return;
            }
        }
    }

    // Locate start of trailing number or identifier
    std::size_t start = expression_.size();
    if (is_digit_char(expression_.back()) || expression_.back() == '.') {
        while (start > 0 && (is_digit_char(expression_[start - 1]) || expression_[start - 1] == '.')) {
            --start;
        }
    } else if (is_ident_char(expression_.back())) {
        while (start > 0 && is_ident_char(expression_[start - 1])) {
            --start;
        }
    } else {
        return;
    }

    if (start == 0) {
        if (expression_ == "0") {
            return;
        }
        expression_.insert(expression_.begin(), '-');
        return;
    }

    // Toggle an existing unary '-' immediately before the token
    if (expression_[start - 1] == '-' &&
        (start == 1 || is_binary_op_char(expression_[start - 2]) || expression_[start - 2] == '(')) {
        expression_.erase(start - 1, 1);
        return;
    }

    const std::string token = expression_.substr(start);
    expression_.replace(start, token.size(), "(-" + token + ")");
}

void CalculatorEngine::memory_clear() {
    memory_ = 0.0;
    has_memory_ = false;
}

void CalculatorEngine::memory_recall() {
    clear_error_if_needed();
    const std::string mem_text = format_number(memory_);
    if (just_evaluated_ || expression_.empty()) {
        expression_ = mem_text;
        just_evaluated_ = false;
        return;
    }

    const char back = expression_.back();
    if (is_binary_op_char(back) || back == '(') {
        expression_ += mem_text;
    } else {
        expression_ += "*" + mem_text;
    }
}

bool CalculatorEngine::memory_add() {
    if (has_error_) {
        return false;
    }
    const double val = expression_.empty() ? ans_ : evaluate().value;
    if (has_error_) {
        return false;
    }
    memory_ = normalize_zero(memory_ + val);
    has_memory_ = true;
    return true;
}

bool CalculatorEngine::memory_subtract() {
    if (has_error_) {
        return false;
    }
    const double val = expression_.empty() ? ans_ : evaluate().value;
    if (has_error_) {
        return false;
    }
    memory_ = normalize_zero(memory_ - val);
    has_memory_ = true;
    return true;
}

void CalculatorEngine::toggle_angle_mode() noexcept {
    angle_mode_ = (angle_mode_ == AngleMode::Degrees) ? AngleMode::Radians : AngleMode::Degrees;
}

void CalculatorEngine::push_history(const std::string& expr, const std::string& formatted, double val) {
    if (history_.size() >= kMaxHistoryEntries) {
        history_.erase(history_.begin());
    }
    history_.push_back(HistoryEntry{expr, formatted, val, angle_mode_});
}

bool CalculatorEngine::recall_history(std::size_t index, bool recall_expression) {
    if (index >= history_.size()) {
        return false;
    }
    clear_error_if_needed();
    const HistoryEntry& entry = history_[index];
    expression_ = recall_expression ? entry.expression : entry.result_text;
    just_evaluated_ = !recall_expression;
    return true;
}

std::string CalculatorEngine::display() const {
    if (has_error_) {
        return error_message_;
    }
    if (expression_.empty()) {
        return "0";
    }
    return expression_;
}

bool CalculatorEngine::run_self_check(std::string* report) {
    std::ostringstream out;
    bool all_ok = true;

    auto check_expr = [&](std::string_view expr, double expected, AngleMode mode = AngleMode::Degrees) {
        CalculatorEngine eng;
        eng.set_angle_mode(mode);
        const EvalResult res = eng.evaluate_expression(expr);
        if (!res.ok || std::fabs(res.value - expected) > 1e-9) {
            all_ok = false;
            out << "[FAIL] " << expr << " expected " << expected << " got "
                << (res.ok ? res.formatted : res.error_message) << "\n";
        }
    };

    auto check_err = [&](std::string_view expr, ErrorCode expected_err) {
        CalculatorEngine eng;
        const EvalResult res = eng.evaluate_expression(expr);
        if (res.ok || res.error != expected_err) {
            all_ok = false;
            out << "[FAIL] " << expr << " expected error " << static_cast<int>(expected_err) << "\n";
        }
    };

    check_expr("2 + 3 * (4 - 1)", 11.0);
    check_expr("2^3^2", 512.0);
    check_expr("-2^2", -4.0);
    check_expr("(-2)^2", 4.0);
    check_expr("5!", 120.0);
    check_expr("10 % 3", 1.0);
    check_expr("2pi", 2.0 * std::numbers::pi);
    check_expr("2(3+4)", 14.0);
    check_expr("(1+2)(3+4)", 21.0);
    check_expr("sin(30) + cos(60)", 1.0, AngleMode::Degrees);
    check_expr("sin(pi/2)", 1.0, AngleMode::Radians);
    check_expr("ln(e^2) + log(1000) + sqrt(16) + cbrt(-27) + abs(-5)", 11.0);
    check_err("1 / 0", ErrorCode::DivisionByZero);
    check_err("sqrt(-1)", ErrorCode::Domain);
    check_err("2 + * 3", ErrorCode::Syntax);

    CalculatorEngine keypad;
    keypad.press_digit(1);
    keypad.press_digit(2);
    keypad.press_operator('+');
    keypad.press_digit(8);
    const EvalResult r1 = keypad.evaluate();
    if (!r1.ok || r1.formatted != "20" || !keypad.memory_add() || keypad.memory_value() != 20.0) {
        all_ok = false;
        out << "[FAIL] keypad/memory check\n";
    }

    if (all_ok) {
        out << "ccalc self-check passed (all engine checks OK)\n";
    }
    if (report != nullptr) {
        *report = out.str();
    }
    return all_ok;
}

}  // namespace ccalc
