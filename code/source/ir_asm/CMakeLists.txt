cmake_minimum_required(VERSION 3.15)
project(ir_asm VERSION 1.0.0 LANGUAGES C)

# 设置C标准
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)


# 包含目录
include_directories(
    ${CODE_PATH}/include
    ${CODE_PATH}/source/ir_asm/include
    ${CODE_PATH}/source/compiler/parser/include
)


# 主可执行文件
# add_executable(ir_asm 
#     ${CODE_PATH}/source/ir_asm/source/ir_gen.c
#     ${CODE_PATH}/source/ir_asm/source/asm_gen.c
# )


add_library(ir_asm STATIC
    ${CODE_PATH}/source/ir_asm/source/ir_gen.c
    ${CODE_PATH}/source/ir_asm/source/register_alloc.c
    ${CODE_PATH}/source/ir_asm/source/asm_gen.c
)

# target_link_libraries(DropLang PRIVATE

# )