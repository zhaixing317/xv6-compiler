/* L5 负例：函数重定义（预期报错且不产出 .s） */
int foo() { return 1; }
int foo() { return 2; }
int main() { return foo(); }
