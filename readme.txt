程序编译四个步骤：
1、预处理： gcc -E source.c -o source.i
2、编译：   gcc -S source.i -o source.s
3、汇编：   gcc -c source.s -o source.o
4、链接：   gcc source.o -o source

// 编译器实现的几大步骤：
1、词法分析
2、语法分析
3、语义分析
4、中间代码生成
5、编译优化
6、寄存器分配
7、目标代码生成