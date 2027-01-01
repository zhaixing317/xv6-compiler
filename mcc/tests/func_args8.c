/* L5 正例：8 个寄存器参数边界与嵌套调用（预期值 46） */
int sum8(int a, int b, int c, int d, int e, int f, int g, int h) {
    return a + b + c + d + e + f + g + h;
}

int add2(int x, int y) {
    return x + y;
}

int main() {
    return sum8(1, 2, 3, 4, 5, 6, 7, 8) + add2(add2(1, 2), add2(3, 4));
}
