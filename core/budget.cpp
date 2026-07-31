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
#include <set>
#include <stdexcept>
#include <unordered_set>

#include "rmb_expr_parser_core.h"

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

void Budget::Dispatch(
        Rmb budget, const std::function<Rmb(BudgetClass&, BudgetClassItem&)>& init_value_setter) {
    total_budget_ = budget;
    SetInitValues(init_value_setter);
    SetDefaultValues();
    SetValuesFromExpr();
    for (auto& bc : budget_classes_) {
        BalanceInClass(bc);
    }
    std::set<BudgetClass*, BudgetClassPtrCompare> unbalanced;
    for (auto& bc : budget_classes_) {
        if (bc.balance != 0) {
            unbalanced.insert(&bc);
        }
    }
    for (int i = 0; i < 20 && !unbalanced.empty(); ++i) {
        auto* bc = *unbalanced.begin();
        BalanceClassByAction(*bc, unbalanced);
    }
    if (!unbalanced.empty()) {
        Rmb total = std::ranges::fold_left(
                unbalanced | std::views::transform([](const auto* bc) { return bc->balance; }),
                Rmb::Of(), std::plus());
        std::cout << common::print::Styled(std::format("未能平衡预算, balance={}", total.Format()),
                             common::print::Foreground::kFgRed)
                  << std::endl;
    }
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
        for (auto& [name, weight, priority, expr, init_val, default_val, actual_val] : clz.items) {
            std::cout << PadStyled(std::format("{}/{}", clz.name, name), 30);
            double initial_weight = weight * clz.weight;
            Rmb initial_budget =
                    std::floor(initial_weight * static_cast<double>(total_budget_.value));
            double actual_weight = static_cast<double>(actual_val.value) /
                    static_cast<double>(total_budget_.value);
            Rmb actual_budget = actual_val;
            std::cout << PadStyled(std::format("{}", init_val.Format()), 10);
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
            total_original += init_val;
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
            if (item_data.contains("priority") && item_data["priority"].is_number_integer()) {
                item.priority = item_data["priority"].get<int>();
            }
            bc.items.push_back(std::move(item));
        }
        if (clz_data.contains("priority") && clz_data["priority"].is_number_integer()) {
            bc.priority = clz_data["priority"].get<int>();
        }

        std::ranges::sort(bc.items, [](auto& i1, auto& i2) { return i1.priority < i2.priority; });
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
    for (auto& bc : budget_classes_) {
        NormalizeItemWeights("预算条目", bc.items);
    }
}

void Budget::SetInitValues(const std::function<Rmb(BudgetClass&, BudgetClassItem&)>& getter) {
    for (auto& clz : budget_classes_) {
        for (auto& item : clz.items) {
            item.init_value = getter(clz, item);
            item.value += item.init_value;
        }
    }
}

template <typename I>
Rmb ComputeDefault(const std::vector<I>& vec, I& item, Rmb& rest, const Rmb& total) {
    Rmb result;
    if (&vec.back() == &item) {
        result = rest;
        rest = 0;
    } else {
        result = std::floor(static_cast<double>(total.value) * item.weight);
        rest -= result;
    }
    return result;
}

void Budget::SetDefaultValues() {
    Rmb bc_rest = total_budget_;
    for (auto& bc : budget_classes_) {
        Rmb item_total = ComputeDefault(budget_classes_, bc, bc_rest, total_budget_);
        Rmb item_rest = item_total;
        for (auto& item : bc.items) {
            item.default_value = ComputeDefault(bc.items, item, item_rest, item_total);
            item.value += item.default_value;
        }
    }
}

void Budget::SetValuesFromExpr() {
    for (auto& bc : budget_classes_) {
        for (auto& item : bc.items) {
            SetItemValueFromExpr(bc, item);
        }
    }
}

void Budget::SetItemValueFromExpr(BudgetClass& bc, BudgetClassItem& item) {
    if (item.value_expr.empty()) {
        return;
    }
    Rmb old = item.value;
    rmb_expr_parser_core_.SetDefaultValue(item.default_value);
    rmb_expr_parser_core_.SetValue(old);
    auto ci = common::CompilerInput::FromString(item.value_expr);
    try {
        rmb_expr_parser_.Parse(rmb_expr_lexer_, *ci);
    } catch (common::CompileError& e) {
        std::cerr << e.FormatErrorMessage() << std::endl;
        throw std::runtime_error(std::format("无法从表达式更新预算: {}/{}", bc.name, item.name));
    }
    item.value = rmb_expr_parser_core_.result();
    bc.balance += old - item.value;
}

void Budget::BalanceInClass(BudgetClass& bc) {
    if (bc.balance == 0) {
        return;
    }
    if (bc.balance > 0) {
        BalanceInClass<true>(bc);
    } else {
        BalanceInClass<false>(bc);
    }
}

// 向预算类中存入或提取金额
void Budget::Move(BudgetClass& bc, Rmb value) {
    bc.balance += value;
    BalanceInClass(bc);
}

BudgetClass& Budget::GetBudgetClass(const std::string& name) {
    if (!budget_class_map_.contains(name)) {
        throw std::runtime_error("unknown budget class: " + name);
    }
    return budget_classes_[budget_class_map_[name]];
}

void Budget::BalanceClassByAction(
        BudgetClass& bc, std::set<BudgetClass*, BudgetClassPtrCompare>& unbalanced) {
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
    apc.set_budget_class(bc);
    apc.set_unbalanced(unbalanced);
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
