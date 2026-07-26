//
// Created by PC on 2026/7/19.
//

#include "rmb.h"

#include <iomanip>
#include <sstream>

std::string Rmb::Format() const {
    std::ostringstream oss;
    int64_t val = value;
    if (val < 0) {
        oss << "-";
        val = -val;
    }
    int64_t yuan = val / 100;
    int64_t fen = val % 100;
    oss << yuan << "." << std::setw(2) << std::setfill('0') << fen;
    return oss.str();
}

Rmb Rmb::Parse(const std::string& str) {
    if (str.empty()) {
        throw std::invalid_argument("Rmb::Parse: empty string");
    }

    size_t pos = 0;
    bool negative = false;
    // 处理可选负号
    if (str[0] == '-') {
        negative = true;
        pos = 1;
    } else if (str[0] == '+') {
        pos = 1;
    }

    // 整数部分
    int64_t integer = 0;
    bool has_integer = false;
    while (pos < str.size() && std::isdigit(static_cast<unsigned char>(str[pos]))) {
        // 检查溢出（简化：若超过 int64_t/100 则直接报错）
        if (integer > (INT64_MAX - (str[pos] - '0')) / 10) {
            throw std::invalid_argument("Rmb::Parse: integer part too large");
        }
        integer = integer * 10 + (str[pos] - '0');
        has_integer = true;
        ++pos;
    }

    // 处理小数点
    int64_t decimal = 0;
    int decimal_digits = 0;
    if (pos < str.size() && str[pos] == '.') {
        ++pos;
        // 解析小数部分，最多两位
        while (pos < str.size() && std::isdigit(static_cast<unsigned char>(str[pos]))) {
            if (decimal_digits == 2) {
                throw std::invalid_argument("Rmb::Parse: more than 2 decimal digits");
            }
            decimal = decimal * 10 + (str[pos] - '0');
            ++decimal_digits;
            ++pos;
        }
        // 如果小数点后没有数字，也视为错误（可视为0，但规范通常要求有数字）
        // 此处我们允许无数字（视为0）
        // 但如果有小数点，允许小数部分为空，则 decimal_digits == 0
    }

    // 检查是否还有剩余字符（不允许）
    if (pos != str.size()) {
        throw std::invalid_argument("Rmb::Parse: invalid characters after number");
    }

    // 如果没有任何数字（例如只有负号或小数点），错误
    if (!has_integer && decimal_digits == 0) {
        throw std::invalid_argument("Rmb::Parse: no digits found");
    }

    // 将整数部分和小数部分组合成以分为单位
    int64_t total = integer * 100 + decimal;
    // 如果小数部分不足两位，补零（实际上 decimal 已经是数值，如 "1.2" 被解析为 2，乘以1？）
    // 我们按 decimal_digits 处理：
    if (decimal_digits == 0) {
        total = integer * 100;  // 无小数部分，视为 .00
    } else if (decimal_digits == 1) {
        total = integer * 100 + decimal * 10;  // 如 "1.2" 变为 1.20 = 120 分
    } else if (decimal_digits == 2) {
        total = integer * 100 + decimal;  // "1.23" 变为 123 分
    }

    if (negative) {
        total = -total;
    }

    // 检查是否溢出 int64_t
    if (negative) {
        if (total > INT64_MAX) {
            throw std::invalid_argument("Rmb::Parse: value too large (negative)");
        }
        // 注意负数的最小值：-9223372036854775808，其绝对值比 INT64_MAX 大1，但我们的整数部分+小数部分不会超过这个。
    } else {
        if (total > INT64_MAX) {
            throw std::invalid_argument("Rmb::Parse: value too large");
        }
    }

    return total;
}
