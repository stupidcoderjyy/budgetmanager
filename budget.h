//
// Created by PC on 2026/7/19.
//

#ifndef BUDGETMANAGER_BUDGET_H
#define BUDGETMANAGER_BUDGET_H

#include <nlohmann/json.hpp>
#include <string>
#include <vector>

#include "rmb.h"

struct Item {
    std::string name;
    double weight_norm;
    Rmb allocated{};
    Rmb original{};
};

class Budget {
public:
    explicit Budget(const std::string& json_file);
    void SetTotalBudget(Rmb total);
    void SetCurrent(const std::function<Rmb(Item&)>& getter);
    void Print() const;
    const std::vector<Item>& items() const { return items_; }

private:
    std::vector<Item> items_;
    Rmb total_budget_{};

    void LoadFromJson(const nlohmann::json& j);
    static void NormalizeWeights(
            const nlohmann::json& j, std::unordered_map<std::string, double>& weights);
};

#endif  // BUDGETMANAGER_BUDGET_H