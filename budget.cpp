//
// Created by PC on 2026/7/19.
//

#include "budget.h"

#include <stupidcoder/common/util/print_util.h>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <stdexcept>

Budget::Budget(const std::string& json_file) {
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
    LoadFromJson(j);
}

void Budget::LoadFromJson(const nlohmann::json& j) {
    std::unordered_map<std::string, double> category_weights;
    NormalizeWeights(j, category_weights);

    for (auto& [cat_name, cat_data] : j.items()) {
        if (!cat_data.contains("items") || !cat_data["items"].is_object()) {
            throw std::runtime_error(
                    std::format("分类 '{}' 缺少 items 字段或类型不正确", cat_name));
        }
        const auto& items_json = cat_data["items"];
        std::unordered_map<std::string, double> item_weights;
        NormalizeWeights(items_json, item_weights);
        for (auto& [item_name, item_data] : items_json.items()) {
            Item item;
            item.name = std::format("{}/{}", cat_name, item_name);
            item.weight_norm = item_weights[item_name] * category_weights[cat_name];
            items_.push_back(std::move(item));
        }
    }
}

void Budget::NormalizeWeights(
        const nlohmann::json& j, std::unordered_map<std::string, double>& weights) {
    double total_weights = 0.0;
    for (auto& [name, data] : j.items()) {
        if (data.contains("weight") && data["weight"].is_number()) {
            auto w = data["weight"].get<double>();
            total_weights += w;
            weights[name] = w;
        } else {
            throw std::runtime_error(std::format("'{}' 缺少 weight 字段或类型不正确", name));
        }
    }
    if (total_weights == 0) {
        throw std::runtime_error("所有分类的权重之和为 0，无法归一化");
    }
    for (auto& w : weights | std::views::values) {
        w /= total_weights;
    }
}

void Budget::SetTotalBudget(Rmb total) {
    total_budget_ = total;
    switch (auto size = items_.size()) {
        case 0:
            break;
        case 1:
            items_[0].allocated = total;
            break;
        default: {
            Rmb actual{};
            for (int i = 0; i < size - 1; ++i) {
                Rmb delta = std::floor(static_cast<double>(total.value) * items_[i].weight_norm);
                items_[i].allocated = delta;
                actual += delta;
            }
            items_.back().allocated = total - actual;
            break;
        }
    }
}

void Budget::SetCurrent(const std::function<Rmb(Item&)>& getter) {
    for (auto& item : items_) {
        item.original = getter(item);
    }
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
    for (const auto& [name, weight, alloc, orig] : items_) {
        std::cout << PadStyled(name, 30);
        std::cout << PadStyled(std::format("{:.2f}%", weight * 100.0), 10);
        std::cout << PadStyled(std::format("{}", orig.Format()), 10);
        std::cout << PadStyled(std::format("{}", alloc.Format()), 10);
        std::cout << PadStyled(std::format("{}", (alloc + orig).Format()), 10);
        std::cout << '\n';
        total_weight += weight;
        total_alloc += alloc;
        total_original += orig;
        total_budget += alloc + orig;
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