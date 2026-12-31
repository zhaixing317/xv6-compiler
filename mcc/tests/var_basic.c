/* L3 正例：局部变量声明、初始化、读写与多语句顺序执行（预期值 30） */
int main() {
    int a = 10;
    int b;
    b = a + 5;
    a = b * 2;
    return a;
}
