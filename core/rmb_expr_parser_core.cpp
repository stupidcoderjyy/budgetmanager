//
// Created by PC on 2026/7/22.
//

#include "rmb_expr_parser_core.h"

#include <format>

#include "budget_class.h"

namespace rmb_expr {

common::TokenMatchResult TokenRmb::OnMatched(const std::string& lexeme, common::CompilerInput& ci) {
    val = Rmb::Parse(lexeme);
    return common::TokenMatchResult::kAccept;
}

common::TokenMatchResult TokenId::OnMatched(const std::string& lexeme, common::CompilerInput& ci) {
    val = lexeme;
    return common::TokenMatchResult::kAccept;
}

void RmbExprLexerCore::InitTokenSuppliers(std::vector<common::TokenSupplier>& vec) {
    vec[7] = [] { return std::make_unique<TokenRmb>(); };
    vec[6] = [] { return std::make_unique<common::TokenSingle>(); };
    vec[4] = [] { return std::make_unique<TokenRmb>(); };
    vec[3] = [] { return std::make_unique<common::TokenSingle>(); };
    vec[2] = [] { return std::make_unique<TokenRmb>(); };
    vec[1] = [] { return std::make_unique<TokenId>(); };
}

RmbExprParserCore::RmbExprParserCore() : RmbExprParserData() {
    functions_["min"] = {[](auto& stack) {
        Rmb v1 = stack.top();
        stack.pop();
        Rmb v2 = stack.top();
        stack.pop();
        stack.push(std::min(v1.value, v2.value));
    }, 2};
    functions_["max"] = {[](auto& stack) {
        Rmb v1 = stack.top();
        stack.pop();
        Rmb v2 = stack.top();
        stack.pop();
        stack.push(std::max(v1.value, v2.value));
    }, 2};
    functions_["clamp"] = {[](auto& stack) {
        Rmb max = stack.top();
        stack.pop();
        Rmb min = stack.top();
        stack.pop();
        if (max < min) {
            throw std::runtime_error("clamp(): max < min");
        }
        Rmb value = stack.top();
        stack.pop();
        stack.push(std::clamp(value, min, max));
    }, 3};
}

void RmbExprParserCore::SetVariables(const BudgetClassItem& item) {
    SetVariables(item.init_value, item.default_value, item.value);
}

void RmbExprParserCore::SetVariables(Rmb init_val, Rmb default_val, Rmb val) {
    variables_["init_value"] = init_val;
    variables_["default_value"] = default_val;
    variables_["value"] = val;
    result_ = val;
}

// ROOT → expr
void RmbExprParserCore::ReduceRoot(const std::vector<std::unique_ptr<Token>>& props) {
    result_ = stack_.top();
    stack_.pop();
}

// expr → expr '+' expr
void RmbExprParserCore::ReduceExpr0(const std::vector<std::unique_ptr<Token>>& props) {
    Rmb v2 = stack_.top();
    stack_.pop();
    Rmb v1 = stack_.top();
    stack_.pop();
    stack_.push(v1 + v2);
}

// expr → expr '-' expr
void RmbExprParserCore::ReduceExpr1(const std::vector<std::unique_ptr<Token>>& props) {
    Rmb v2 = stack_.top();
    stack_.pop();
    Rmb v1 = stack_.top();
    stack_.pop();
    stack_.push(v1 - v2);
}

// expr → '-' expr
void RmbExprParserCore::ReduceExpr2(const std::vector<std::unique_ptr<Token>>& props) {
    Rmb v = stack_.top();
    stack_.pop();
    stack_.push(-v);
}

// expr → '(' expr ')'
void RmbExprParserCore::ReduceExpr3(const std::vector<std::unique_ptr<Token>>& props) {}

// expr → @id '(' args ')'
void RmbExprParserCore::ReduceExpr4(const std::vector<std::unique_ptr<Token>>& props) {
    const auto& func_name = props[0]->Cast<TokenId>().val;
    if (!functions_.contains(func_name)) {
        throw std::runtime_error("unknown function: " + func_name);
    }
    auto& [f, argc] = functions_[func_name];
    if (argc != argc_) {
        throw std::runtime_error(std::format(
                "function {} requires {} arguments, but was given {}", func_name, argc, argc_));
    }
    f(stack_);
}

// expr → @rmb
void RmbExprParserCore::ReduceExpr5(const std::vector<std::unique_ptr<Token>>& props) {
    stack_.push(props[0]->Cast<TokenRmb>().val);
}

// expr → @id
void RmbExprParserCore::ReduceExpr6(const std::vector<std::unique_ptr<Token>>& props) {
    const auto& var_name = props[0]->Cast<TokenId>().val;
    stack_.push(variables_[var_name]);
}
// args → arg
void RmbExprParserCore::ReduceArgs0(const std::vector<std::unique_ptr<Token>>& props) {
    argc_ = 1;
}

// args → args ',' arg
void RmbExprParserCore::ReduceArgs1(const std::vector<std::unique_ptr<Token>>& props) {
    argc_++;
}

// arg → expr
void RmbExprParserCore::ReduceArg(const std::vector<std::unique_ptr<Token>>& props) {}

}  // namespace rmb_expr