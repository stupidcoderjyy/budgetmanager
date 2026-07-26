//
// Created by PC on 2026/7/26.
//

#include <compile/compiler_input.h>
#include <gtest/gtest.h>

#include "budget.h"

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

TEST(ActionParserTest, Store1) {
    Budget budget("test_budget_1.json");
    budget.Shift("一", Rmb::Of(300));
    ASSERT_EQ(Rmb::Of(50), budget.GetBudgetClass("一").items[0].value);
    ASSERT_EQ(Rmb::Of(100), budget.GetBudgetClass("一").items[1].value);
    ASSERT_EQ(Rmb::Of(100), budget.GetBudgetClass("一").items[2].value);
    ASSERT_EQ(Rmb::Of(50), budget.GetBudgetClass("二").items[0].value);
    ASSERT_EQ(Rmb::Of(), budget.GetBudgetClass("一").balance);
    ASSERT_EQ(Rmb::Of(), budget.GetBudgetClass("二").balance);
}

TEST(ActionParserTest, Store2) {
    Budget budget("test_budget_2.json");
    budget.Shift("A", Rmb::Of(200));
    ASSERT_EQ(Rmb::Of(100), budget.GetBudgetClass("A").items[0].value);
    ASSERT_EQ(Rmb::Of(75), budget.GetBudgetClass("B").items[0].value);
    ASSERT_EQ(Rmb::Of(25), budget.GetBudgetClass("C").items[0].value);
    ASSERT_EQ(Rmb::Of(), budget.GetBudgetClass("A").balance);
    ASSERT_EQ(Rmb::Of(), budget.GetBudgetClass("B").balance);
    ASSERT_EQ(Rmb::Of(), budget.GetBudgetClass("C").balance);
}

TEST(ActionParserTest, Extract1) {
    Budget budget("test_budget_3.json");
    budget.Shift("B", Rmb::Of(200));
    budget.Shift("A", Rmb::Of(-100));
    ASSERT_EQ(Rmb::Of(), budget.GetBudgetClass("A").items[0].value);
    ASSERT_EQ(Rmb::Of(100), budget.GetBudgetClass("B").items[0].value);
    ASSERT_EQ(Rmb::Of(), budget.GetBudgetClass("A").balance);
    ASSERT_EQ(Rmb::Of(), budget.GetBudgetClass("B").balance);
}

TEST(ActionParserTest, Extract2) {
    Budget budget("test_budget_4.json");
    budget.Shift("B", Rmb::Of(50));
    budget.Shift("C", Rmb::Of(200));
    budget.Shift("A", Rmb::Of(-100));
    ASSERT_EQ(Rmb::Of(), budget.GetBudgetClass("A").items[0].value);
    ASSERT_EQ(Rmb::Of(), budget.GetBudgetClass("B").items[0].value);
    ASSERT_EQ(Rmb::Of(150), budget.GetBudgetClass("C").items[0].value);
    ASSERT_EQ(Rmb::Of(), budget.GetBudgetClass("A").balance);
    ASSERT_EQ(Rmb::Of(), budget.GetBudgetClass("B").balance);
    ASSERT_EQ(Rmb::Of(), budget.GetBudgetClass("C").balance);
}

TEST(ActionParserTest, Lock) {
    Budget budget("test_budget_5.json");
    ASSERT_ANY_THROW(budget.Shift("A", Rmb::Of(200)));
}

TEST(ActionParserTest, GlobalStoreFailure) {
    Budget budget("test_budget_6.json");
    ASSERT_ANY_THROW(budget.Shift("A", Rmb::Of(200)));
}

TEST(ActionParserTest, GlobalExtractFailure) {
    Budget budget("test_budget_7.json");
    ASSERT_ANY_THROW(budget.Shift("A", Rmb::Of(-200)));
}