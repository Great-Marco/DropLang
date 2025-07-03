cmake_minimum_required(VERSION 3.15)
project(DropLang VERSION 1.0.0 LANGUAGES C)

# 设置C标准
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# 获取源码目录，将相对路径转换为绝对路径
get_filename_component(CODE_PATH "./" ABSOLUTE BASE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")


# 设置输出目录
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/output")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/output")

# 确保目录存在
file(MAKE_DIRECTORY ${CMAKE_RUNTIME_OUTPUT_DIRECTORY})

# 包含目录
include_directories(
    # include
    # source/utils/include
    # source/preprocessor/include
    # source/compiler/includes
    ${CODE_PATH}/source/preprocessor/include
)

# 添加子目录
add_subdirectory(source/preprocessor)
# add_subdirectory(source/utils)
# add_subdirectory(source/compiler)
# add_subdirectory(source/linker)

# 主可执行文件
add_executable(droplang source/main.c)

target_link_libraries(droplang PRIVATE
    preprocessor
    # compiler
    # linker
    # utils
)

# 添加测试
# enable_testing()
# add_subdirectory(test)