//
// Created by PC on 2026/7/19.
//

#ifndef BUDGETMANAGER_BUDGET_H
#define BUDGETMANAGER_BUDGET_H

#include <compile/parser.h>

#include <nlohmann/json.hpp>
#include <string>
#include <unordered_set>
#include <vector>

#include "action_parser_core.h"
#include "rmb.h"
#include "rmb_expr_parser_core.h"

struct BudgetClassItem {
    std::string name;
    double weight;
    std::string value_expr;
    Rmb original{};
    Rmb value{};
};

enum class BalanceActions { kPositive, kNegative };

struct BudgetClass {
    std::string name;
    double weight;
    std::unordered_map<BalanceActions, std::string> balance_actions;
    std::vector<BudgetClassItem> items;
    Rmb balance{};
    bool locked = false;

    void Lock();
    void Unlock();
};

class Budget {
public:
    explicit Budget(const std::string& json_file);
    void SetCurrent(const std::function<Rmb(BudgetClass&, BudgetClassItem&)>& getter);
    void Dispatch(Rmb budget);
    Rmb Shift(const std::string& name, Rmb value);
    // Rmb Extract(const std::string& name, Rmb value);
    void Print() const;

    const BudgetClass& GetBudgetClass(const std::string& name) const;

private:
    static constexpr int kMaxActions = 20;
    Rmb total_budget_{};
    std::vector<BudgetClass> budget_classes_;
    std::unordered_map<std::string, size_t> budget_class_map_;
    rmb_expr::RmbExprLexerCore rmb_expr_lexer_core_;
    rmb_expr::RmbExprParserCore rmb_expr_parser_core_;
    common::Lexer rmb_expr_lexer_;
    common::Parser rmb_expr_parser_;
    action::ActionLexerCore action_lexer_core_;
    common::Lexer action_lexer_;
    void LoadJson(const nlohmann::json& j);
    void NormalizeWeight();
    void UpdateClass(BudgetClass& bc, std::unordered_set<int>& potential_items);
    Rmb Shift(BudgetClass& bc, Rmb value);
    // Rmb Extract(BudgetClass& bc, Rmb value);
    void RunAction(BudgetClass& bc);
};

#endif  // BUDGETMANAGER_BUDGET_H