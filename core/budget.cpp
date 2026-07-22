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

#include "rmb_expr_parser_core.h"

Budget::Budget(const std::string& json_file): rmb_expr_lexer_(rmb_expr_lexer_core_), rmb_expr_parser_(rmb_expr_parser_core_) {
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
}

void Budget::SetCurrent(const std::function<Rmb(BudgetClass&, BudgetClassItem&)>& getter) {
    for (auto& clz : budget_classes_) {
        for (auto& item : clz.items) {
            item.original = getter(clz, item);
        }
    }
}

void Budget::Dispatch(Rmb budget) {
    NormalizeWeight();
    Rmb actual_total{};
    for (int i = 0; i < budget_classes_.size(); ++i) {
        auto& clz = budget_classes_[i];
        if (i == budget_classes_.size() - 1) {
            Store(clz, budget - actual_total);
        } else {
            Rmb delta = std::floor(static_cast<double>(budget.value) * clz.weight);
            Store(clz, delta);
            actual_total += delta;
        }
    }
}

void Budget::Store(const std::string& name, Rmb value) {
    if (!budget_class_map_.contains(name)) {
        throw std::runtime_error("unknown budget class: " + name);
    }
    Store(budget_classes_[budget_class_map_[name]], value);
}

void Budget::Print() const {
    using namespace common::print;
    std::cout << '\n';
    std::cout << PadStyled("类型", 30);
    std::cout << PadStyled("权重", 10);
    std::cout << PadStyled("初始预算", 10);
    std::cout << PadStyled("分配预算", 10);
    std::cout << PadStyled("预算", 10);
    std::cout << '\n';
    double total_weight = 0;
    Rmb total_alloc{}, total_original{}, total_budget{};
    for (auto& clz : budget_classes_) {
        for (auto& [name, weight, actions, orig, value] : clz.items) {
            std::cout << PadStyled(name, 30);
            double w = weight * clz.weight;
            std::cout << PadStyled(std::format("{:.2f}%", w * 100.0), 10);
            std::cout << PadStyled(std::format("{}", orig.Format()), 10);
            std::cout << PadStyled(std::format("{}", value.Format()), 10);
            std::cout << PadStyled(std::format("{}", (value + orig).Format()), 10);
            std::cout << '\n';
            total_weight += w;
            total_alloc += value;
            total_original += orig;
            total_budget += value + orig;
        }
    }
    std::cout << std::string(70, '-') << '\n';
    std::cout << PadStyled("总预算", 30);
    std::cout << PadStyled(std::format("{:.2f}%", total_weight * 100.0), 10);
    std::cout << PadStyled(total_original.Format(), 10);
    std::cout << PadStyled(total_alloc.Format(), 10);
    std::cout << PadStyled(total_budget.Format(), 10);
    std::cout << '\n';
    std::cout.flush();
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
                if (act_name == "overflow" && act_data.is_string()) {
                    bc.balance_actions[BalanceActions::kPositive] = act_data.get<std::string>();
                } else if (act_name == "deficit" && act_data.is_string()) {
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

void Budget::Store(BudgetClass& bc, Rmb value) {
    value += bc.balance;
    bc.balance = 0;
    // 计算默认值
    Rmb actual_total{};
    for (auto& item : bc.items) {
        Rmb delta = std::floor(static_cast<double>(value.value) * item.weight);
        item.value += delta;
        actual_total += delta;
    }
    if (!bc.items.empty()) {
        bc.items.back().value += value - actual_total;
    }
    // 覆盖默认值
    for (auto& item : bc.items) {
        Rmb old = item.value;
        rmb_expr_parser_core_.SetDefaultValue(old);
        auto ci = common::CompilerInput::FromString(item.value_expr);
        rmb_expr_parser_.Parse(rmb_expr_lexer_, *ci);
        item.value = rmb_expr_parser_core_.result();
        bc.balance += old - item.value;
    }
    if (bc.balance == 0) {
        return;
    }
    // 处理剩余值
    if (bc.balance > 0) {
        //TODO 处理溢出值
    } else {
        //TODO
    }
}
