set(TARGET budgetmanager_core)

add_library(${TARGET} STATIC
        budget.cpp
        rmb.h
        rmb.cpp
        budget.h
        rmb_expr_parser_core.cpp
        rmb_expr_parser_core.h
)

target_link_libraries(${TARGET} PRIVATE
        stupidcoder::common
        stupidcoder::rmb_expr_parser
        stupidcoder::action_parser
        nlohmann_json::nlohmann_json
)

add_library(stupidcoder::budgetmanager_core ALIAS ${TARGET})
target_include_directories(${TARGET} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})