/* L3 负例：同函数重复声明变量（预期报错且不产出 .s） */
int main() {
    int a = 1;
    int a = 2;
    return a;
}
