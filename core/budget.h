//
// Created by PC on 2026/7/19.
//

#ifndef BUDGETMANAGER_BUDGET_H
#define BUDGETMANAGER_BUDGET_H

#include <compile/parser.h>

#include <nlohmann/json.hpp>
#include <set>
#include <string>
#include <vector>

#include "action_parser_core.h"
#include "budget_class.h"
#include "rmb_expr_parser_core.h"

class Budget {
public:
    explicit Budget(const std::string& json_file);
    void Dispatch(Rmb budget,
            const std::function<Rmb(BudgetClass&, BudgetClassItem&)>& init_value_setter);
    void Move(BudgetClass& bc, Rmb value);
    void Move(const std::string& bc, Rmb value) { return Move(GetBudgetClass(bc), value); }
    BudgetClass& GetBudgetClass(const std::string& name);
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
    void SetInitValues(const std::function<Rmb(BudgetClass&, BudgetClassItem&)>& getter);
    void SetDefaultValues();
    void SetValuesFromExpr();
    void SetItemValueFromExpr(BudgetClass& bc, BudgetClassItem& item);
    template <bool positive>
    void BalanceInClass(BudgetClass& bc);
    void BalanceInClass(BudgetClass& bc);
    void BalanceClassByAction(
            BudgetClass& bc, std::set<BudgetClass*, BudgetClassPtrCompare>& unbalanced);
};

template <bool positive>
void Budget::BalanceInClass(BudgetClass& bc) {
    // 优先级高的最先存入
    // 假设所有的条目都可以被操作
    std::deque<int> q_main, q_help;
    if constexpr (positive) {
        for (int i = 0; i < bc.items.size(); ++i) {
            q_main.push_back(i);
        }
    } else {
        for (int i = static_cast<int>(bc.items.size()) - 1; i >= 0; --i) {
            q_main.push_back(i);
        }
    }
    // 如果一个条目在经过表达式计算之后预算不变，则该条目不可写入
    while (bc.balance * (positive ? 1 : -1) > 0 && !q_main.empty()) {
        while (!q_main.empty()) {
            auto& item = bc.items[q_main.front()];
            Rmb old = bc.balance;
            item.value += old;
            bc.balance = 0;
            SetItemValueFromExpr(bc, item);
            if (bc.balance == 0) {
                break;
            }
            if (bc.balance != old) {
                q_help.push_back(q_main.front());
            }
            q_main.pop_front();
        }
        std::swap(q_main, q_help);
    }
}

#endif  // BUDGETMANAGER_BUDGET_H