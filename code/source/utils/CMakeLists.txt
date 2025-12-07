cmake_minimum_required(VERSION 3.15)
project(utils VERSION 1.0.0 LANGUAGES C)

# 设置C标准
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)


# 包含目录
include_directories(
    ${CODE_PATH}/include
    ${CODE_PATH}/source/utils/include
)


# 主可执行文件
# add_executable(compiler
# )


add_library(utils STATIC
    ${CODE_PATH}/source/utils/source/gm_file.c
    ${CODE_PATH}/source/utils/source/gm_pool.c
    ${CODE_PATH}/source/utils/source/gm_error.c
    ${CODE_PATH}/source/utils/source/gm_stack.c
    ${CODE_PATH}/source/utils/source/gm_region.c
    ${CODE_PATH}/source/utils/source/gm_string.c
    ${CODE_PATH}/source/utils/source/gm_hashtable.c
)

# target_link_libraries(DropLang PRIVATE

# )