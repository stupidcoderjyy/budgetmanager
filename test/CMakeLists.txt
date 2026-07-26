enable_testing()
include(GoogleTest)

set(TARGET budgetmanager_test)

set(TEST_SRC
        rmb_expr_parser_test.cpp
        action_parser_test.cpp
)

add_executable(${TARGET} ${TEST_SRC})

target_link_libraries(${TARGET} PRIVATE
        stupidcoder::budgetmanager_core
        stupidcoder::common
        stupidcoder::rmb_expr_parser
        stupidcoder::action_parser
        GTest::gtest_main
)

file(GLOB JSON_FILES "${CMAKE_CURRENT_SOURCE_DIR}/*.json")
if(JSON_FILES)
    add_custom_target(copy_test_json_files
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${JSON_FILES}
            $<TARGET_FILE_DIR:${TARGET}>   # 目标文件目录，与测试工作目录一致
            COMMENT "Copying test json files to runtime directory"
    )
    add_dependencies(${TARGET} copy_test_json_files)
endif()

gtest_discover_tests(${TARGET}
        WORKING_DIRECTORY ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}
)