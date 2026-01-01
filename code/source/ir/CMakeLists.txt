cmake_minimum_required(VERSION 3.15)
project(ir VERSION 1.0.0 LANGUAGES C)

# 设置C标准
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)


# 包含目录
include_directories(
    ${CODE_PATH}/include
    ${CODE_PATH}/source/ir/ir_gen/include
    ${CODE_PATH}/source/ir/ir_opt/include
    ${CODE_PATH}/source/ir/reg_alloc/include
)


# 主可执行文件
# add_executable(ir
#    ${CODE_PATH}/source/ir/ir_gen/source/ir_gen.c
#    ${CODE_PATH}/source/ir/ir_opt/source/ir_opt.c
#    ${CODE_PATH}/source/ir/reg_alloc/source/register_alloc.c
# )


add_library(ir STATIC
    ${CODE_PATH}/source/ir/ir_gen/source/ir_gen.c
    ${CODE_PATH}/source/ir/ir_opt/source/ir_opt.c
    ${CODE_PATH}/source/ir/reg_alloc/source/graph_color.c
    ${CODE_PATH}/source/ir/reg_alloc/source/register_alloc.c
)

# target_link_libraries(DropLang PRIVATE

# )