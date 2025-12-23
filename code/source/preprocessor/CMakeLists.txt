cmake_minimum_required(VERSION 3.15)
project(preprocessor VERSION 1.0.0 LANGUAGES C)

# 设置C标准
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)


# 包含目录
include_directories(
    ${CODE_PATH}/include
    ${CODE_PATH}/source/preprocessor/include
)


# 主可执行文件
# add_executable(preprocessor 
#     ${CODE_PATH}/source/preprocessor/source/preprocessor.c
#     ${CODE_PATH}/source/preprocessor/source/marco.c
#     ${CODE_PATH}/source/preprocessor/source/directive.c
# )


add_library(preprocessor STATIC
    ${CODE_PATH}/source/preprocessor/source/marco.c
    ${CODE_PATH}/source/preprocessor/source/directive.c
    ${CODE_PATH}/source/preprocessor/source/logic_line.c
    ${CODE_PATH}/source/preprocessor/source/preprocessor.c
)

# target_link_libraries(DropLang PRIVATE

# )