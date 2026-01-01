// 开心超人
#define A  '\n'     
#define B   10
#if 1
    #ifdef A
        #undef A
            #ifndef B
            #define A   10
            #else
            #define A   3
            #endif
    #else
        #define A   2
    #endif

#elif 2
    int a = A;

#else
    #ifdef B
        #define A   1
    #else
        #define A   2
    #endif

#undef A
    int a = A;
#endif

int main()
{
    int a = A;
    int b = B;
    int c = 0;
    c = a + b;

    return c;
}
