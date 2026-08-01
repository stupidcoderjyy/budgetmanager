#include <Windows.h>
#include <util/print_util.h>

#include <iostream>
#include <string>

#include "core/budget.h"

using std::uint64_t;

Rmb ReadRmb() {
    std::string line;
    std::getline(std::cin, line);
    if (line.empty()) {
        return 0ULL;
    }
    try {
        return Rmb::Parse(line);
    } catch (...) {
        std::cerr << "输入无效，使用默认值 0\n";
        return 0ULL;
    }
}

Rmb ReadCurrentBalance(BudgetClass& clz, BudgetClassItem& item) {
    std::cout << clz.name << "/" << item.name << ": ";
    return ReadRmb();
}

int main(int argc, char* argv[]) {
    try {
        SetConsoleOutputCP(CP_UTF8);  // 使控制台支持 UTF-8（Windows）
        if (argc < 2) {
            std::cerr << "用法: " << argv[0] << " <json文件>\n";
            return 1;
        }
        Budget budget(argv[1]);
        std::cout << "总预算: ";
        budget.Dispatch(ReadRmb(), &ReadCurrentBalance);
        budget.Print();
    } catch (const std::exception& e) {
        using common::print::Foreground;
        using common::print::Styled;
        std::cout << Styled(std::format("错误: {}", e.what()), Foreground::kFgRed) << std::endl;
    }
    std::cout << "\n按任意键退出...";
    std::cin.get();
    return 0;
}