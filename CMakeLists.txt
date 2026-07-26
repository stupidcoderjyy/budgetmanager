cmake_minimum_required(VERSION 4.2)
project(budgetmanager)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_FLAGS_DEBUG  "-O0 -g")
set(CMAKE_CXX_FLAGS_RELEASE "-O2 -DNDEBUG")

set(LIB_PREFIX_PATH "C:/msys64/mingw64")
list(PREPEND CMAKE_PREFIX_PATH ${LIB_PREFIX_PATH})
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

find_package(nlohmann_json REQUIRED)
find_package(stupidcoder REQUIRED)

add_executable(${PROJECT_NAME} main.cpp)

target_link_libraries(${PROJECT_NAME}
        stupidcoder::common
        stupidcoder::budgetmanager_core
        stupidcoder::rmb_expr_parser
        stupidcoder::action_parser
)

add_subdirectory(core)
add_subdirectory(rmb_expr_parser)
add_subdirectory(action_parser)
add_subdirectory(thirdparty)
add_subdirectory(test)

# 复制 example.json 到构建目录
add_custom_target(copy_example_json_files
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${CMAKE_CURRENT_SOURCE_DIR}/example.json
            $<TARGET_FILE_DIR:${PROJECT_NAME}>
        COMMENT "Copying example.json to runtime directory"
)
add_dependencies(${PROJECT_NAME} copy_example_json_files)

# 代码格式化
find_program(CLANG_FORMAT
        NAMES clang-format
        PATHS ${LIB_PREFIX_PATH}/bin
        NO_DEFAULT_PATH  # 仅搜索指定路径，不搜索系统默认路径
)
if(NOT CLANG_FORMAT)
    find_program(CLANG_FORMAT NAMES clang-format)
endif()

if(CLANG_FORMAT)
    file(GLOB_RECURSE ALL_SOURCE_FILES
            "${PROJECT_SOURCE_DIR}/core/*.cpp"
            "${PROJECT_SOURCE_DIR}/core/*.h"
    )
    list(APPEND ALL_SOURCE_FILES
            main.cpp
    )
    add_custom_target(format
            COMMAND ${CLANG_FORMAT} -i -style=file ${ALL_SOURCE_FILES}
            COMMENT "Running clang-format on all source files."
            WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}
    )
    add_dependencies(${PROJECT_NAME} format)

    message(STATUS "clang-format found at ${CLANG_FORMAT}")
else()
    message(WARNING "clang-format not found. The 'format' target will not be available.")
endif()