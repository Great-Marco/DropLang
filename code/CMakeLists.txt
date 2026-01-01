cmake_minimum_required(VERSION 3.15)
project(DropLang VERSION 1.0.0 LANGUAGES C)


# 设置C标准
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)


# 获取源码目录，将相对路径转换为绝对路径
get_filename_component(CODE_PATH "./" ABSOLUTE BASE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
message(STATUS "CODE_PATH = ${CODE_PATH}")


# 设置输出目录
if(NOT MSVC)
    # 输出目录如：build/GCC/output
    set(OUTPUT_DIR "${CMAKE_BINARY_DIR}/output")

    set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${OUTPUT_DIR}")
    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${OUTPUT_DIR}")
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${OUTPUT_DIR}")

    message(STATUS "OUTPUT_DIR = ${OUTPUT_DIR}")

else()

    # MSVC特殊处理，用Visual Stuido 2022 打开构建
    message(STATUS "please open ${PROJECT_NAME}.sln and build")
endif()

# 确保目录存在
file(MAKE_DIRECTORY ${CMAKE_RUNTIME_OUTPUT_DIRECTORY})


# 主可执行文件
add_executable(droplang source/main.c)


# 检查C编译器ID
message(STATUS "Detected compiler: ${CMAKE_C_COMPILER_ID}")

# 配置编译选项
if(CMAKE_C_COMPILER_ID STREQUAL "GNU")
    message(STATUS "Compiler: GCC (Version ${CMAKE_C_COMPILER_VERSION})")

    # GCC专属设置
    set(COMPILER_IS_GCC 1)
    add_compile_options(-fdiagnostics-color=always)
    target_compile_options(droplang PRIVATE -Wall -Wextra)

elseif(CMAKE_C_COMPILER_ID STREQUAL "Clang")
    message(STATUS "Compiler: Clang (Version ${CMAKE_C_COMPILER_VERSION})")

    # Clang专属设置
    set(COMPILER_IS_CLANG 1)
    add_compile_options(-fcolor-diagnostics)
    target_compile_options(droplang PRIVATE -Wall -Wextra)
    set(OUTPUT_ROOT "Clang")

elseif(MSVC)
    message(STATUS "Compiler: MSVC")

    # MSVC设置
    target_compile_options(droplang PRIVATE /W4 /permissive-)
    add_definitions(-D_USE_MATH_DEFINES)

else()
    message(WARNING "Unknown compiler: ${CMAKE_C_COMPILER_ID}")
endif()



# 设置 droplang 为启动项目
if(MSVC)
    set_property(DIRECTORY ${CMAKE_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT droplang)
endif()


# 包含目录
include_directories(
    ${CODE_PATH}/include
    ${CODE_PATH}/source/utils/include
    ${CODE_PATH}/source/preprocessor/include
    ${CODE_PATH}/source/compiler/lexer/include
    ${CODE_PATH}/source/compiler/parser/include
    ${CODE_PATH}/source/compiler/semantic/include
    ${CODE_PATH}/source/ir/ir_gen/include
    ${CODE_PATH}/source/ir/ir_opt/include
    ${CODE_PATH}/source/ir/reg_alloc/include
    ${CODE_PATH}/source/assembly/include
    ${CODE_PATH}/source/linker/include
)

# 添加子目录
add_subdirectory(source/utils)
add_subdirectory(source/preprocessor)
add_subdirectory(source/compiler)
add_subdirectory(source/ir)
add_subdirectory(source/assembly)
add_subdirectory(source/linker)


# 链接库
target_link_libraries(droplang PRIVATE
    utils
    preprocessor
    compiler
    ir
    assembly
    linker
)

# 添加测试
# enable_testing()
# add_subdirectory(test)