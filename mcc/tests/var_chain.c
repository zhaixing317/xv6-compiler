/* L3 正例：连等赋值右结合与提前 return 统一尾声（预期值 14） */
int main() {
    int a = 1;
    int b = 2;
    int c = 3;
    a = b = c + 4;
    return a + b;
    a = 99;
    return a;
}
