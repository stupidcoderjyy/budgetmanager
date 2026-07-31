//
// Created by PC on 2026/7/26.
//

#include <compile/compiler_input.h>
#include <gtest/gtest.h>

#include "budget.h"

constexpr auto kZeroBudgetSetter = [](BudgetClass&,BudgetClassItem&) {
    return Rmb::Of(0);
};

TEST(ActionParserTest, Lexer) {
    action::ActionLexerCore alc;
    common::Lexer lexer(alc);
    auto parse = [](common::Lexer& l, const std::string& s) {
        auto ci = common::CompilerInput::FromString(s);
        return l.NextToken(*ci)->Cast<action::TokenString>().val;
    };
    ASSERT_EQ("一二三", parse(lexer, "$一二三$"));
    ASSERT_EQ("一二", parse(lexer, "$一二$"));
    ASSERT_EQ("一", parse(lexer, "$一$"));
    ASSERT_EQ("", parse(lexer, "$$"));
}

TEST(ActionParserTest, Default) {
    Budget budget("test_budget_1.json");
    budget.Dispatch(Rmb::Of(800), kZeroBudgetSetter);
    ASSERT_EQ(Rmb::Of(200), budget.GetBudgetClass("A").items[0].value);
    ASSERT_EQ(Rmb::Of(100), budget.GetBudgetClass("A").items[1].value);
    ASSERT_EQ(Rmb::Of(100), budget.GetBudgetClass("A").items[2].value);
    ASSERT_EQ(Rmb::Of(400), budget.GetBudgetClass("B").items[0].value);
    ASSERT_EQ(Rmb::Of(), budget.GetBudgetClass("A").balance);
    ASSERT_EQ(Rmb::Of(), budget.GetBudgetClass("B").balance);
}

TEST(ActionParserTest, Expr) {
    Budget budget("test_budget_2.json");
    budget.Dispatch(Rmb::Of(100), kZeroBudgetSetter);
    ASSERT_EQ(Rmb::Of(20), budget.GetBudgetClass("A").items[0].value);
    ASSERT_EQ(Rmb::Of(30), budget.GetBudgetClass("A").items[1].value);
    ASSERT_EQ(Rmb::Of(20), budget.GetBudgetClass("A").items[2].value);
    ASSERT_EQ(Rmb::Of(30), budget.GetBudgetClass("A").items[3].value);
    ASSERT_EQ(Rmb::Of(), budget.GetBudgetClass("A").balance);
}

TEST(ActionParserTest, BalanceInClass) {
    Budget budget("test_budget_3.json");
    budget.Dispatch(Rmb::Of(200), kZeroBudgetSetter);
    ASSERT_EQ(Rmb::Of(75), budget.GetBudgetClass("A").items[0].value);
    ASSERT_EQ(Rmb::Of(25), budget.GetBudgetClass("A").items[1].value);
    ASSERT_EQ(Rmb::Of(25), budget.GetBudgetClass("B").items[0].value);
    ASSERT_EQ(Rmb::Of(75), budget.GetBudgetClass("B").items[1].value);
    ASSERT_EQ(Rmb::Of(), budget.GetBudgetClass("A").balance);
    ASSERT_EQ(Rmb::Of(), budget.GetBudgetClass("B").balance);
}

TEST(ActionParserTest, BalanceIter1) {
    Budget budget("test_budget_4.json");
    budget.Dispatch(Rmb::Of(100), kZeroBudgetSetter);
    ASSERT_EQ(Rmb::Of(75), budget.GetBudgetClass("A").items[0].value);
    ASSERT_EQ(Rmb::Of(25), budget.GetBudgetClass("B").items[0].value);
    ASSERT_EQ(Rmb::Of(), budget.GetBudgetClass("A").balance);
    ASSERT_EQ(Rmb::Of(), budget.GetBudgetClass("B").balance);
}

TEST(ActionParserTest, BalanceIter2) {
    for (char ch = 'a' ; ch <= 'd' ; ch++) {
        Budget budget(std::format("test_budget_5{}.json", ch));
        budget.Dispatch(Rmb::Of(200), kZeroBudgetSetter);
        ASSERT_EQ(Rmb::Of(75), budget.GetBudgetClass("A").items[0].value);
        ASSERT_EQ(Rmb::Of(65), budget.GetBudgetClass("B").items[0].value);
        ASSERT_EQ(Rmb::Of(60), budget.GetBudgetClass("C").items[0].value);
        ASSERT_EQ(Rmb::Of(0), budget.GetBudgetClass("D").items[0].value);
        ASSERT_EQ(Rmb::Of(), budget.GetBudgetClass("A").balance);
        ASSERT_EQ(Rmb::Of(), budget.GetBudgetClass("B").balance);
        ASSERT_EQ(Rmb::Of(), budget.GetBudgetClass("C").balance);
        ASSERT_EQ(Rmb::Of(), budget.GetBudgetClass("D").balance);
    }
}