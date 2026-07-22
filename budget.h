//
// Created by PC on 2026/7/19.
//

#ifndef BUDGETMANAGER_BUDGET_H
#define BUDGETMANAGER_BUDGET_H

#include <nlohmann/json.hpp>
#include <string>
#include <vector>

#include "rmb.h"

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
};

class Budget {
public:
    explicit Budget(const std::string& json_file);
    void SetCurrent(const std::function<Rmb(BudgetClass&, BudgetClassItem&)>& getter);
    void Dispatch(Rmb budget);
    void Store(const std::string& name, Rmb value);
    void Print() const;

private:
    Rmb total_budget_{};
    std::vector<BudgetClass> budget_classes_;
    std::unordered_map<std::string, size_t> budget_class_map_;
    void LoadJson(const nlohmann::json& j);
    void NormalizeWeight();
    static void Store(BudgetClass& bc, Rmb value);
};

#endif  // BUDGETMANAGER_BUDGET_H