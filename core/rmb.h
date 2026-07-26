//
// Created by PC on 2026/7/19.
//

#ifndef BUDGETMANAGER_RMB_H
#define BUDGETMANAGER_RMB_H
#include <cstdint>
#include <stdexcept>
#include <string>

struct Rmb {
    int64_t value;  // 以“分”为单位

    // 构造函数
    explicit Rmb(double val) : value(static_cast<int64_t>(val)) {}  // 禁止隐式浮点转换
    Rmb(int64_t val) : value(val) {}                                // 允许整数隐式转换
    Rmb() : value(0) {}                                             // 默认构造

    static Rmb Of(int64_t yuan = 0, int64_t fen = 0) { return yuan * 100 + fen; }

    // 格式化方法
    std::string Format() const;
    static Rmb Parse(const std::string& str);

    // ---- 成员运算符 ----
    Rmb operator+(const Rmb& other) const { return {value + other.value}; }
    Rmb operator-(const Rmb& other) const { return {value - other.value}; }
    Rmb operator*(int64_t scalar) const { return {value * scalar}; }
    Rmb operator/(int64_t scalar) const {
        if (scalar == 0) throw std::runtime_error("Division by zero");
        return {value / scalar};
    }

    Rmb& operator+=(const Rmb& other) {
        value += other.value;
        return *this;
    }
    Rmb& operator-=(const Rmb& other) {
        value -= other.value;
        return *this;
    }
    Rmb& operator*=(int64_t scalar) {
        value *= scalar;
        return *this;
    }
    Rmb& operator/=(int64_t scalar) {
        if (scalar == 0) throw std::runtime_error("Division by zero");
        value /= scalar;
        return *this;
    }

    Rmb operator-() const { return {-value}; }  // 一元负号

    // ----- 比较运算符（非成员函数，便于隐式转换） -----
    friend bool operator==(const Rmb& lhs, const Rmb& rhs) { return lhs.value == rhs.value; }
    friend bool operator!=(const Rmb& lhs, const Rmb& rhs) { return !(lhs == rhs); }
    friend bool operator<(const Rmb& lhs, const Rmb& rhs) { return lhs.value < rhs.value; }
    friend bool operator<=(const Rmb& lhs, const Rmb& rhs) { return lhs.value <= rhs.value; }
    friend bool operator>(const Rmb& lhs, const Rmb& rhs) { return lhs.value > rhs.value; }
    friend bool operator>=(const Rmb& lhs, const Rmb& rhs) { return lhs.value >= rhs.value; }

    // ---- 友元流输出 ----
    friend std::ostream& operator<<(std::ostream& os, const Rmb& rmb) {
        os << rmb.Format();
        return os;
    }
};

#define PP_COUNT(...) PP_COUNT_IMPL(__VA_ARGS__, 8, 7, 6, 5, 4, 3, 2, 1, 0)
#define PP_COUNT_IMPL(_0, _1, _2, _3, _4, _5, _6, _7, _8, N, ...) N
#define PP_CONCAT(a, b) PP_CONCAT_IMPL(a, b)
#define PP_CONCAT_IMPL(a, b) a##b
#define RMB_0(x) Rmb::Of(x)
#define RMB_1(x, y) Rmb::Of(x, y)
#define RMB(...) PP_CONCAT(RMB_, PP_COUNT(__VA_ARGS__))(__VA_ARGS__)

#endif  //BUDGETMANAGER_RMB_H
