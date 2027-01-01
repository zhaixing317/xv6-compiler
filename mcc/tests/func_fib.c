/* L5 正例：双分支递归斐波那契（预期值 13） */
int fib(int n) {
    if (n <= 1) return n;
    return fib(n - 1) + fib(n - 2);
}

int main() {
    return fib(7);
}
