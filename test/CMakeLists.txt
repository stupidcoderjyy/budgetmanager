enable_testing()
include(GoogleTest)

set(TARGET budgetmanager_test)

set(TEST_SRC
        rmb_expr_parser_test.cpp
)

add_executable(${TARGET} ${TEST_SRC})

target_link_libraries(${TARGET} PRIVATE
        stupidcoder::budgetmanager_core
        stupidcoder::common
        stupidcoder::rmb_expr_parser
        stupidcoder::action_parser
        GTest::gtest_main
)

gtest_discover_tests(${TARGET}
        WORKING_DIRECTORY ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}
)