/* L3 负例：非法左值赋值（预期报错且不产出 .s） */
int main() {
    int a = 1;
    (a + 1) = 5;
    return a;
}
