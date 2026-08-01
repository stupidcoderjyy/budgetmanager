//
// Created by PC on 2026/7/22.
//

#include <gtest/gtest.h>
#include <stupidcoder/common/compile/parser.h>
#include <stupidcoder/common/compile/compiler_input.h>

#include "rmb_expr_parser_core.h"

Rmb Parse(const std::string& expr, Rmb default_val = 0) {
    rmb_expr::RmbExprParserCore pc;
    pc.SetVariables(0, default_val, 0);
    rmb_expr::RmbExprLexerCore lc;
    common::Lexer lexer(lc);
    common::Parser parser(pc);
    auto ci = common::CompilerInput::FromString(expr);
    try {
        parser.Parse(lexer, *ci);
    } catch (common::CompileError& e) {
        std::cerr << e.FormatErrorMessage() << std::endl;
        throw;
    }
    return pc.result();
}

#define TEST_NUM_0(x) ASSERT_EQ(RMB(x), Parse(#x))
#define TEST_NUM_1(x, y) ASSERT_EQ(RMB(x, y), Parse(RMB(x,y).Format()))
#define TEST_NUM(...)  PP_CONCAT(TEST_NUM_, PP_COUNT(__VA_ARGS__))(__VA_ARGS__)

TEST(RmbExprParserTest, ParseConstant) {
    TEST_NUM(9);
    TEST_NUM(-10);
    TEST_NUM(10, 2);
    TEST_NUM(10, 25);
    TEST_NUM(-10, 25);
    TEST_NUM(-10, 252);
    ASSERT_THROW(Parse("10.252"), common::CompileError);
    ASSERT_NO_THROW(Parse(""));
}

TEST(RmbExprParserTest, FuncMin) {
    ASSERT_EQ(Rmb::Of(5), Parse("min(10, 5)"));
    ASSERT_EQ(Rmb::Of(5), Parse("min(10, default_value)", Rmb::Of(5)));
    ASSERT_THROW(Parse("min(10)"), common::CompileError);
    ASSERT_THROW(Parse("min(10,20,30)"), common::CompileError);
}

TEST(RmbExprParserTest, FuncClamp) {
    ASSERT_EQ(Rmb::Of(10), Parse("clamp(10, 5, 20)"));
    ASSERT_EQ(Rmb::Of(5), Parse("clamp(-5, 5, 20)"));
    ASSERT_EQ(Rmb::Of(20), Parse("clamp(40, 5, 20)"));
    ASSERT_EQ(Rmb::Of(6), Parse("clamp(default_value, 5, 20)", Rmb::Of(6)));
    ASSERT_THROW(Parse("clamp(10)"), common::CompileError);
    ASSERT_THROW(Parse("clamp(10, 20)"), common::CompileError);
    ASSERT_THROW(Parse("clamp(1, 20, 5)"), common::CompileError);
}