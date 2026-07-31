//
// Created by PC on 2026/7/25.
//

#include "action_parser_core.h"

#include <format>

#include "budget.h"

namespace action {

common::TokenMatchResult TokenId::OnMatched(const std::string& lexeme, common::CompilerInput& ci) {
    val = lexeme;
    return common::TokenMatchResult::kAccept;
}

common::TokenMatchResult TokenString::OnMatched(
        const std::string& lexeme, common::CompilerInput& ci) {
    val = lexeme.substr(1, lexeme.size() - 2);
    return common::TokenMatchResult::kAccept;
}

void ActionLexerCore::InitTokenSuppliers(std::vector<common::TokenSupplier>& vec) {
    vec[3] = [] { return std::make_unique<common::TokenSingle>(); };
    vec[2] = [] { return std::make_unique<TokenId>(); };
    vec[1] = [] { return std::make_unique<TokenString>(); };
}

ActionParserCore::ActionParserCore(Budget& budget)
    : ActionParserData(), budget_(budget), budget_class_(), unbalanced_() {
    functions_["reject"] = {[](auto&, int) { return ReturnType::kReject; }, 0};

    functions_["move"] = {[this](auto&, int) {
        auto& bc = budget_.GetBudgetClass(stack_.top());
        budget_.Move(bc, budget_class_->balance);
        budget_class_->balance = 0;
        unbalanced_->erase(budget_class_);
        if (bc.balance == 0) {
            unbalanced_->erase(&bc);
        } else {
            unbalanced_->insert(&bc);
        }
        stack_.pop();
        return ReturnType::kAccept;
    }, 1};
}

// ROOT → stmt
void ActionParserCore::ReduceRoot(const std::vector<std::unique_ptr<Token>>& props) {}
// stmt → @id '(' arg_list ')'
void ActionParserCore::ReduceStmt(const std::vector<std::unique_ptr<Token>>& props) {
    const auto& func_name = props[0]->Cast<TokenId>().val;
    if (!functions_.contains(func_name)) {
        throw std::runtime_error("unknown function: " + func_name);
    }
    auto& [f, argc] = functions_[func_name];
    if (argc != ARGC_ANY && argc != argc_) {
        throw std::runtime_error(std::format(
                "function {} requires {} arguments, but was given {}", func_name, argc, argc_));
    }
    return_type_ = f(stack_, argc_);
}
// expr → @string
void ActionParserCore::ReduceExpr(const std::vector<std::unique_ptr<Token>>& props) {
    stack_.push(props[0]->Cast<TokenString>().val);
}
// arg_list → args
void ActionParserCore::ReduceArgList0(const std::vector<std::unique_ptr<Token>>& props) {}
// arg_list → ε
void ActionParserCore::ReduceArgList1(const std::vector<std::unique_ptr<Token>>& props) {
    argc_ = 0;
}
// args → arg
void ActionParserCore::ReduceArgs0(const std::vector<std::unique_ptr<Token>>& props) {
    argc_ = 1;
}
// args → args ',' arg
void ActionParserCore::ReduceArgs1(const std::vector<std::unique_ptr<Token>>& props) {
    argc_++;
}
// arg → expr
void ActionParserCore::ReduceArg(const std::vector<std::unique_ptr<Token>>& props) {}

}  // namespace action