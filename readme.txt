程序编译四个步骤：
1、预处理： gcc -E source.c -o source.i
2、编译：   gcc -S source.i -o source.s
3、汇编：   gcc -c source.s -o source.o
4、链接：   gcc source.o -o source