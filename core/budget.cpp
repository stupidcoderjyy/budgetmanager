//
// Created by PC on 2026/7/19.
//

#include "budget.h"

#include <compile/compiler_input.h>
#include <stupidcoder/common/util/print_util.h>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <unordered_set>

#include "rmb_expr_parser_core.h"

void BudgetClass::Lock() {
    if (locked) {
        throw std::runtime_error(std::format("不能对已锁定的预算类'{}'执行操作", name));
    }
    locked = true;
}

void BudgetClass::Unlock() {
    locked = false;
}

Budget::Budget(const std::string& json_file)
    : rmb_expr_lexer_(rmb_expr_lexer_core_),
      rmb_expr_parser_(rmb_expr_parser_core_),
      action_lexer_(action_lexer_core_) {
    std::ifstream file(json_file);
    if (!file.is_open()) {
        throw std::runtime_error("无法打开文件: " + json_file);
    }
    nlohmann::json j;
    try {
        file >> j;
    } catch (const nlohmann::json::parse_error& e) {
        throw std::runtime_error("JSON 解析错误: " + std::string(e.what()));
    }
    LoadJson(j);
    NormalizeWeight();
}

void Budget::SetCurrent(const std::function<Rmb(BudgetClass&, BudgetClassItem&)>& getter) {
    for (auto& clz : budget_classes_) {
        for (auto& item : clz.items) {
            item.original = getter(clz, item);
            item.value = item.original;
            total_budget_ += item.original;
        }
    }
}

void Budget::Dispatch(Rmb budget) {
    total_budget_ += budget;
    Rmb actual_total{};
    for (int i = 0; i < budget_classes_.size(); ++i) {
        auto& clz = budget_classes_[i];
        if (i == budget_classes_.size() - 1) {
            Shift(clz, budget - actual_total);
        } else {
            Rmb delta = std::floor(static_cast<double>(budget.value) * clz.weight);
            Shift(clz, delta);
            actual_total += delta;
        }
    }
}

Rmb Budget::Shift(const std::string& name, Rmb value) {
    if (!budget_class_map_.contains(name)) {
        throw std::runtime_error("unknown budget class: " + name);
    }
    return Shift(budget_classes_[budget_class_map_[name]], value);
}

void Budget::Print() const {
    using namespace common::print;
    std::cout << '\n';
    std::cout << PadStyled("类型", 30);
    std::cout << PadStyled("初始预算", 10);
    std::cout << PadStyled("预设权重", 10);
    std::cout << PadStyled("预设预算", 10);
    std::cout << PadStyled("实际权重", 10);
    std::cout << PadStyled("实际预算", 10);
    std::cout << '\n';
    double total_weight_actual = 0;
    Rmb total_original, total_budget_actual;
    for (auto& clz : budget_classes_) {
        for (auto& [name, weight, actions, orig, value] : clz.items) {
            std::cout << PadStyled(std::format("{}/{}", clz.name, name), 30);
            double initial_weight = weight * clz.weight;
            Rmb initial_budget =
                    std::floor(initial_weight * static_cast<double>(total_budget_.value));
            double actual_weight =
                    static_cast<double>(value.value) / static_cast<double>(total_budget_.value);
            Rmb actual_budget = value;
            std::cout << PadStyled(std::format("{}", orig.Format()), 10);
            std::cout << PadStyled(std::format("{:.2f}%", initial_weight * 100.0), 10);
            std::cout << PadStyled(std::format("{}", initial_budget.Format()), 10);

            std::cout << PadStyled(std::format("{:.2f}%", actual_weight * 100.0), 10);
            std::cout << PadStyled(std::format("{}", actual_budget.Format()), 10);
            if (Rmb delta = actual_budget - initial_budget; delta < -5) {
                std::cout << PadStyled(delta.Format(), 3, Align::kLeft, Foreground::kFgRed);
            } else if (delta > 5) {
                std::cout << PadStyled("+" + delta.Format(), 3, Align::kLeft, Foreground::kFgGreen);
            }
            std::cout << '\n';
            total_original += orig;
            total_weight_actual += actual_weight;
            total_budget_actual += actual_budget;
        }
    }
    std::cout << std::string(90, '-') << '\n';
    std::cout << PadStyled("总预算", 30);
    std::cout << PadStyled(total_original.Format(), 10);
    std::cout << PadStyled("", 10);
    std::cout << PadStyled("", 10);
    std::cout << PadStyled(std::format("{:.2f}%", total_weight_actual * 100.0), 10);
    std::cout << PadStyled(std::format("{}", total_budget_actual.Format()), 10);
    std::cout << std::endl;
}

const BudgetClass& Budget::GetBudgetClass(const std::string& name) const {
    if (!budget_class_map_.contains(name)) {
        throw std::runtime_error("未知预算类: " + name);
    }
    return budget_classes_[budget_class_map_.at(name)];
}

void Budget::LoadJson(const nlohmann::json& j) {
    for (auto& [clz_name, clz_data] : j.items()) {
        if (!clz_data.contains("items") || !clz_data["items"].is_object()) {
            throw std::runtime_error(
                    std::format("分类 '{}' 缺少 items 字段或类型不正确", clz_name));
        }
        BudgetClass bc{};
        bc.name = clz_name;
        if (!clz_data.contains("weight") || !clz_data["weight"].is_number()) {
            throw std::runtime_error(std::format("'{}' 缺少 weight 字段或类型不正确", clz_name));
        }
        bc.weight = clz_data["weight"].get<double>();

        if (clz_data.contains("actions")) {
            for (const auto& actions_item = clz_data["actions"].items();
                    auto& [act_name, act_data] : actions_item) {
                if (act_name == "b+" && act_data.is_string()) {
                    bc.balance_actions[BalanceActions::kPositive] = act_data.get<std::string>();
                } else if (act_name == "b-" && act_data.is_string()) {
                    bc.balance_actions[BalanceActions::kNegative] = act_data.get<std::string>();
                } else {
                    throw std::runtime_error(
                            std::format("操作: '{}' 不可识别或类型不正确", act_name));
                }
            }
        }

        for (const auto& items_json = clz_data["items"];
                auto& [item_name, item_data] : items_json.items()) {
            BudgetClassItem item;
            item.name = item_name;
            if (!item_data.contains("weight") || !item_data["weight"].is_number()) {
                throw std::runtime_error(
                        std::format("'{}' 缺少 weight 字段或类型不正确", item_name));
            }
            item.weight = item_data["weight"].get<double>();
            if (item_data.contains("value") && item_data["value"].is_string()) {
                item.value_expr = item_data["value"].get<std::string>();
            }
            bc.items.push_back(std::move(item));
        }
        budget_class_map_[clz_name] = budget_classes_.size();
        budget_classes_.push_back(std::move(bc));
    }
}

template <typename I>
void NormalizeItemWeights(const std::string& type, std::vector<I>& items) {
    double total_weight = 0;
    for (I& i : items) {
        if (i.weight < 0) {
            throw std::runtime_error(std::format("{}'{}'的权重为负", type, i.name));
        }
        total_weight += i.weight;
    }
    if (total_weight == 0) {
        throw std::runtime_error(std::format("{}的权重和为0", type));
    }
    for (I& i : items) {
        i.weight /= total_weight;
    }
}

void Budget::NormalizeWeight() {
    NormalizeItemWeights("预算类", budget_classes_);
    for (auto& clz : budget_classes_) {
        NormalizeItemWeights("预算条目", clz.items);
    }
}

void Budget::UpdateClass(BudgetClass& bc, std::unordered_set<int>& potential_items) {
    // 覆盖默认值
    for (int i : potential_items) {
        auto& item = bc.items[i];
        if (item.value_expr.empty()) {
            continue;
        }
        Rmb old = item.value;
        rmb_expr_parser_core_.SetDefaultValue(old);
        auto ci = common::CompilerInput::FromString(item.value_expr);
        try {
            rmb_expr_parser_.Parse(rmb_expr_lexer_, *ci);
        } catch (common::CompileError& e) {
            std::cerr << e.FormatErrorMessage() << std::endl;
            throw std::runtime_error(std::format("无法更新预算: {}/{}", bc.name, item.name));
        }
        item.value = rmb_expr_parser_core_.result();
        bc.balance += old - item.value;
    }
}

Rmb Budget::Shift(BudgetClass& bc, Rmb value) {
    bc.Lock();
    bc.balance += value;
    // 对于剩余值，首先尝试在类内部再分配
    Rmb old_balance;
    bool use_weight = true;
    std::unordered_set<int> potential_items;
    std::vector<Rmb> old_values;
    for (int i = 0; i < bc.items.size(); i++) {
        potential_items.insert(i);
        old_values.push_back(bc.items[i].value);
    }
    int iter = 0;
    do {
        if (bc.balance == 0) {
            break;
        }
        old_balance = bc.balance;
        // 计算默认值
        Rmb actual_total{};
        int size = 0;
        for (int i : potential_items) {
            auto& item = bc.items[i];
            Rmb delta;
            if (use_weight) {
                delta = std::floor(static_cast<double>(old_balance.value) * item.weight);
            } else {
                delta = std::floor(static_cast<double>(old_balance.value) /
                                   static_cast<double>(potential_items.size()));
            }
            if (delta < 0) {
                delta = -std::min(-delta, item.value);
            }
            actual_total += delta;
            if (++size == potential_items.size() && old_balance > 0) {
                delta += old_balance - actual_total;
            }
            item.value += delta;
            bc.balance -= delta;
        }
        UpdateClass(bc, potential_items);
        // 移除预算不变的条目
        std::vector<int> to_remove;
        to_remove.reserve(potential_items.size());
        for (int i : potential_items) {
            if (auto& item = bc.items[i]; item.value == old_values[i]) {
                to_remove.push_back(i);
            } else {
                old_values[i] = item.value;
            }
        }
        for (int i : to_remove) {
            potential_items.erase(i);
        }
        if (iter++ == 10) {
            use_weight = false;
        }
    } while (old_balance != bc.balance);
    // 对于无法再分配的剩余值，执行跨类操作
    RunAction(bc);
    bc.Unlock();
    return bc.balance;
}

void Budget::RunAction(BudgetClass& bc) {
    action::ActionParserCore apc(*this);
    if (bc.balance == 0) {
        return;
    }
    const auto& action_expr = bc.balance > 0 ? bc.balance_actions[BalanceActions::kPositive]
                                             : bc.balance_actions[BalanceActions::kNegative];
    action::ReturnType type;
    if (action_expr.empty()) {
        type = action::ReturnType::kReject;
        goto END;
    }
    apc.set_budget_class(&bc);
    try {
        auto ci = common::CompilerInput::FromString(action_expr);
        common::Parser(apc).Parse(action_lexer_, *ci);
        type = apc.return_type();
    } catch (common::CompileError& e) {
        std::cerr << e.FormatErrorMessage() << std::endl;
        type = action::ReturnType::kFailed;
    }
END:
    switch (type) {
        case action::ReturnType::kAccept:
            break;
        case action::ReturnType::kReject:
            throw std::runtime_error(std::format("预算类'{}'中的操作'{}'被拒绝，当前差值:{}",
                    bc.name, action_expr, bc.balance.Format()));
        case action::ReturnType::kFailed:
            throw std::runtime_error(std::format("预算类'{}'中的操作'{}'执行失败, 当前差值:{}",
                    bc.name, action_expr, bc.balance.Format()));
    }
}
