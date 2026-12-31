/* L3 负例：使用未声明变量（预期报错且不产出 .s） */
int main() {
    int a = 1;
    b = a + 2;
    return a;
}
