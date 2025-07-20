cmake_minimum_required(VERSION 3.15)
project(linker VERSION 1.0.0 LANGUAGES C)

# 设置C标准
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)


# 包含目录
include_directories(
    ${CODE_PATH}/include
    ${CODE_PATH}/source/linker/include
)


# 主可执行文件
# add_executable(linker 
#     ${CODE_PATH}/source/linker/source/directive.c
# )


add_library(linker STATIC
    ${CODE_PATH}/source/linker/source/linker.c
)

# target_link_libraries(DropLang PRIVATE

# )