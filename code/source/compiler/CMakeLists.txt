cmake_minimum_required(VERSION 3.15)
project(compiler VERSION 1.0.0 LANGUAGES C)

# 设置C标准
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)


# 包含目录
include_directories(
    ${CODE_PATH}/include
    ${CODE_PATH}/source/compiler/lexer/include
    ${CODE_PATH}/source/compiler/parser/include
    ${CODE_PATH}/source/compiler/semantic/include
)


# 主可执行文件
# add_executable(compiler 
#     ${CODE_PATH}/source/compiler/lexer/source/lexer.c
#     ${CODE_PATH}/source/compiler/parser/source/parser.c
#     ${CODE_PATH}/source/compiler/parser/source/ast_builder.c
#     ${CODE_PATH}/source/compiler/semantic/source/semantic.c
# )


add_library(compiler STATIC
    ${CODE_PATH}/source/compiler/lexer/source/lexer.c
    ${CODE_PATH}/source/compiler/parser/source/parser.c
    ${CODE_PATH}/source/compiler/parser/source/ast_builder.c
    ${CODE_PATH}/source/compiler/parser/source/ast_visitor.c
    ${CODE_PATH}/source/compiler/parser/source/type_about.c
    ${CODE_PATH}/source/compiler/semantic/source/semantic.c
    ${CODE_PATH}/source/compiler/semantic/source/symbol_table.c
)

# target_link_libraries(DropLang PRIVATE

# )