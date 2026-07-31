//
// Created by PC on 2026/7/25.
//

#ifndef BUDGETMANAGER_ACTION_PARSER_CORE_H
#define BUDGETMANAGER_ACTION_PARSER_CORE_H
#include <compile/lexer.h>

#include <set>
#include <stack>

#include "action_parser_data.h"
#include "budget_class.h"

using common::Token;

class Budget;
struct BudgetClass;

namespace action {

struct TokenId : gen::TokenId {
    std::string val;
    common::TokenMatchResult OnMatched(
            const std::string& lexeme, common::CompilerInput& ci) override;
};

struct TokenString : gen::TokenString {
    std::string val;
    common::TokenMatchResult OnMatched(
            const std::string& lexeme, common::CompilerInput& ci) override;
};

struct ActionLexerCore : gen::ActionLexerData {
    void InitTokenSuppliers(std::vector<common::TokenSupplier>& vec) override;
};

enum class ReturnType { kAccept, kReject, kFailed };

struct FuncInfo {
    std::function<ReturnType(std::stack<std::string>&, int)> func;
    int argc;
};

class ActionParserCore : public gen::ActionParserData {
public:
    explicit ActionParserCore(Budget& budget);
    void set_budget_class(BudgetClass& budget_class) { budget_class_ = &budget_class; }
    void set_unbalanced(std::set<BudgetClass*, BudgetClassPtrCompare>& unbalanced) {
        unbalanced_ = &unbalanced;
    }
    ReturnType return_type() const { return return_type_; }

protected:
    // ROOT → stmt
    void ReduceRoot(const std::vector<std::unique_ptr<Token>>& props) override;
    // stmt → @id '(' arg_list ')'
    void ReduceStmt(const std::vector<std::unique_ptr<Token>>& props) override;
    // expr → @string
    void ReduceExpr(const std::vector<std::unique_ptr<Token>>& props) override;
    // arg_list → args
    void ReduceArgList0(const std::vector<std::unique_ptr<Token>>& props) override;
    // arg_list → ε
    void ReduceArgList1(const std::vector<std::unique_ptr<Token>>& props) override;
    // args → arg
    void ReduceArgs0(const std::vector<std::unique_ptr<Token>>& props) override;
    // args → args ',' arg
    void ReduceArgs1(const std::vector<std::unique_ptr<Token>>& props) override;
    // arg → expr
    void ReduceArg(const std::vector<std::unique_ptr<Token>>& props) override;

private:
    static constexpr int ARGC_ANY = -1;
    std::stack<std::string> stack_;
    std::unordered_map<std::string, FuncInfo> functions_;
    int argc_ = 0;
    ReturnType return_type_ = ReturnType::kReject;
    Budget& budget_;
    BudgetClass* budget_class_;
    std::set<BudgetClass*, BudgetClassPtrCompare>* unbalanced_;
};

}  // namespace action

#endif  //BUDGETMANAGER_ACTION_PARSER_CORE_H
