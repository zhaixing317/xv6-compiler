/* L5 正例：多函数定义与先调用后定义（预期值 36） */
int main() {
    return add(10, 20) + sum3(1, 2, 3);
}

int add(int a, int b) {
    return a + b;
}

int sum3(int x, int y, int z) {
    int t = x + y;
    return t + z;
}
