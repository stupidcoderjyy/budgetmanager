//
// Created by PC on 2026/7/22.
//

#include <gtest/gtest.h>
#include <stupidcoder/common/compile/parser.h>
#include <stupidcoder/common/compile/compiler_input.h>

#include "rmb_expr_parser_core.h"

Rmb Parse(const std::string& expr, Rmb default_val = 0) {
    RmbExprParserCore pc;
    pc.SetDefaultValue(default_val);
    RmbExprLexerCore lc;
    common::Lexer lexer(lc);
    common::Parser parser(pc);
    auto ci = common::CompilerInput::FromString(expr);
    parser.Parse(lexer, *ci);
    return pc.result();
}

TEST(RmbExprParserTest, ParseConstant) {
    ASSERT_EQ(1000, Parse("10"));
    ASSERT_EQ(-1000, Parse("-10"));
    ASSERT_EQ(1020, Parse("10.2"));
    ASSERT_EQ(1025, Parse("10.25"));
    ASSERT_EQ(-1025, Parse("-10.25"));
    ASSERT_THROW(Parse("10.252"), common::CompileError);
    ASSERT_NO_THROW(Parse(""));
}

TEST(RmbExprParserTest, ParseExpr) {
    ASSERT_EQ(500, Parse("MIN(10, 5)"));
    ASSERT_EQ(500, Parse("MIN(10, default_value)", 500));
    ASSERT_THROW(Parse("MIN(10)"), common::CompileError);
    ASSERT_THROW(Parse("MIN(10,20,30)"), common::CompileError);
}