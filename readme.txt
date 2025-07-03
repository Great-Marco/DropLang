程序编译四个步骤：
1、预处理： gcc -E source.c -o source.i
2、编译：   gcc -S source.i -o source.s
3、汇编：   gcc -c source.s -o source.o
4、链接：   gcc source.o -o source

构建编译方式
    以mingw32编译器为例，直接运行脚本或者

手动运行以下命令：
#切换到DropLang/code/build目录
#生成Makefile
    Debug: cmake -G "MinGW Makefiles" -DCMAKE_C_COMPILER=gcc -DCMAKE_MAKE_PROGRAM=mingw32-make -DCMAKE_BUILD_TYPE=Debug ..
    Release: cmake -G "MinGW Makefiles" -DCMAKE_C_COMPILER=gcc -DCMAKE_MAKE_PROGRAM=mingw32-make ..
#执行Makefile
    mingw32-make
#运行程序
    Debug: gdb ./bin/droplang
    Release: ./bin/droplang


自动化脚本build.py命令行：
# 基本用法（构建并运行 Debug 版本）
python build.py --run

# 构建 Release 版本并运行
python build.py --config Release --run

# 清理构建目录
python build.py --clean

# 详细模式输出（显示所有命令和输出）
python build.py --run --verbose

# 指定目标名称和构建参数
python build.py --target-name MyApp --run-args "-v input.txt" --run
    

本工程可以分为以下几个部分
    编码部分：预处理器，编译器，链接器。编译器又可以分为词法分析器、语法分析器、
语义分析器。

    测试部分：对编码部分的每个模块进行的单元测试和整个编码部分的集成测试。


预处理器
    预处理器完成程序的预处理，包含宏展开，删除注释和包含头文件操作。输出干净的
源文件。
    其中，宏数据用哈希存储。


词法分析器
    对预处理器中的结果进行词法分析。通过构造状态转换矩阵，对读取的每一个字符进行
状态转换，最后得到一个终态，输出一个token，当读取完源文件中的最后一个字符时结束，
输出一个token数组。每一个源文件都有对应的一个token数组，token内容包括单词的内容
，单词的种类，单词所在的文件和行数。

语法分析器
    语法分析过程是按需驱动，每需要一个token，就调用词法分析器获取一个，直至获取
完成所有的token，构建出抽象语法树。

语义分析器
    根据抽象语法树进行语义分析。

链接器
    
