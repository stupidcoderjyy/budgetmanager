set(TARGET rmb_expr_parser)

# 生成文件路径
set(GENERATED_FILES
        ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/rmb_expr_parser_data.cpp
        ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/rmb_expr_parser_data.h
)

# 创建目录
file(MAKE_DIRECTORY ${CMAKE_RUNTIME_OUTPUT_DIRECTORY})

# 生成 cc 配置文件
set(SCRIPT "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/${TARGET}_lang.txt")
set(OUT "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}")   # 让生成器输出到构建目录
set(NAMESPACE "rmb_expr::gen")
set(NAME "rmb_expr")

set(GENERATE_CONFIG_OUT ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/${TARGET}_generate_config.cmake)

configure_file(
        ${CMAKE_CURRENT_SOURCE_DIR}/generate_config.cmake.in
        ${GENERATE_CONFIG_OUT}
        @ONLY
)

# 自定义命令：生成源文件
add_custom_command(
        OUTPUT ${GENERATED_FILES}
        COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_SOURCE_DIR}/lang.txt ${SCRIPT}
        COMMAND ${CMAKE_COMMAND} -P ${GENERATE_CONFIG_OUT}
        COMMAND stupidcoder.cc ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/cc.config.json
        WORKING_DIRECTORY ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}
        DEPENDS ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/generate_config.cmake
        COMMENT "Generating rmb_expr_parser data files"
)

add_library(${TARGET} STATIC ${GENERATED_FILES})
add_library(stupidcoder::rmb_expr_parser ALIAS ${TARGET})

# 包含生成的头文件目录（如果有头文件）
target_include_directories(${TARGET} PUBLIC ${CMAKE_RUNTIME_OUTPUT_DIRECTORY})

# 链接库
target_link_libraries(${TARGET} stupidcoder::common)