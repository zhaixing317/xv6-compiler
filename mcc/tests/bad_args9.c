/* L5 负例：形参超过 8 个上限（预期报错且不产出 .s） */
int f9(int a, int b, int c, int d, int e, int f, int g, int h, int i) {
    return a;
}
int main() { return 0; }
