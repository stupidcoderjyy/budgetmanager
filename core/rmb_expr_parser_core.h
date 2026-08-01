//
// Created by PC on 2026/7/22.
//

#ifndef BUDGETMANAGER_RMB_EXPR_PARSER_CORE_H
#define BUDGETMANAGER_RMB_EXPR_PARSER_CORE_H

#include <stack>

#include "rmb.h"
#include "rmb_expr_parser_data.h"

struct BudgetClassItem;
using common::Token;

namespace rmb_expr {

struct TokenRmb : gen::TokenRmb {
    Rmb val{};
    common::TokenMatchResult OnMatched(
            const std::string& lexeme, common::CompilerInput& ci) override;
};

struct TokenId : gen::TokenId {
    std::string val;
    common::TokenMatchResult OnMatched(
            const std::string& lexeme, common::CompilerInput& ci) override;
};

struct RmbExprLexerCore : gen::RmbExprLexerData {
    void InitTokenSuppliers(std::vector<common::TokenSupplier>& vec) override;
};

struct FuncInfo {
    std::function<void(std::stack<Rmb>&)> func;
    int argc;
};

class RmbExprParserCore : public gen::RmbExprParserData {
public:
    RmbExprParserCore();
    Rmb result() const { return result_; }
    void SetVariables(const BudgetClassItem& item);
    void SetVariables(Rmb init_val, Rmb default_val, Rmb val);

protected:
    // ROOT → expr
    void ReduceRoot(const std::vector<std::unique_ptr<Token>>& props) override;
    // expr → expr '+' expr
    void ReduceExpr0(const std::vector<std::unique_ptr<Token>>& props) override;
    // expr → expr '-' expr
    void ReduceExpr1(const std::vector<std::unique_ptr<Token>>& props) override;
    // expr → '-' expr
    void ReduceExpr2(const std::vector<std::unique_ptr<Token>>& props) override;
    // expr → '(' expr ')'
    void ReduceExpr3(const std::vector<std::unique_ptr<Token>>& props) override;
    // expr → @id '(' args ')'
    void ReduceExpr4(const std::vector<std::unique_ptr<Token>>& props) override;
    // expr → @rmb
    void ReduceExpr5(const std::vector<std::unique_ptr<Token>>& props) override;
    // expr → @id
    void ReduceExpr6(const std::vector<std::unique_ptr<Token>>& props) override;
    // args → arg
    void ReduceArgs0(const std::vector<std::unique_ptr<Token>>& props) override;
    // args → args ',' arg
    void ReduceArgs1(const std::vector<std::unique_ptr<Token>>& props) override;
    // arg → expr
    void ReduceArg(const std::vector<std::unique_ptr<Token>>& props) override;

private:
    std::stack<Rmb> stack_;
    std::unordered_map<std::string, Rmb> variables_;
    std::unordered_map<std::string, FuncInfo> functions_;
    int argc_ = 0;
    Rmb result_;
};

}  // namespace rmb_expr

#endif  //BUDGETMANAGER_RMB_EXPR_PARSER_CORE_H
