//
// Created by PC on 2026/7/31.
//

#ifndef BUDGETMANAGER_BUDGET_CLASS_H
#define BUDGETMANAGER_BUDGET_CLASS_H
#include <string>
#include <unordered_map>
#include <vector>

#include "rmb.h"

struct BudgetClassItem {
    std::string name;
    double weight;
    int priority = 0;
    std::string value_expr;
    Rmb init_value;
    Rmb default_value;
    Rmb value{};
};

enum class BalanceActions { kPositive, kNegative };

struct BudgetClass {
    std::string name;
    double weight;
    int priority = 0;
    std::unordered_map<BalanceActions, std::string> balance_actions;
    std::vector<BudgetClassItem> items;
    Rmb balance{};
};

struct BudgetClassPtrCompare {
    bool operator()(const BudgetClass* a, const BudgetClass* b) const {
        // 首要排序键：优先级
        if (a->priority != b->priority) return a->priority > b->priority;
        // 次要排序键：指针地址（保证唯一且稳定）
        return a > b;  // 或使用 std::less<const BudgetClass*>()(a, b)
    }
};

#endif  //BUDGETMANAGER_BUDGET_CLASS_H
