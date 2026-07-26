set(TARGET budgetmanager_core)

add_library(${TARGET} STATIC
        budget.cpp
        rmb.cpp
        rmb_expr_parser_core.cpp
        action_parser_core.cpp
)

target_link_libraries(${TARGET} PRIVATE
        stupidcoder::common
        stupidcoder::rmb_expr_parser
        stupidcoder::action_parser
        nlohmann_json::nlohmann_json
)

add_library(stupidcoder::budgetmanager_core ALIAS ${TARGET})
target_include_directories(${TARGET} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})