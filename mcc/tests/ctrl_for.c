/* L4 正例：for 三段全写、省略与 for(;;) 提前 return（预期值 45） */
int main() {
    int i;
    int sum = 0;
    for (i = 0; i < 10; i = i + 1) {
        sum = sum + i;
    }
    for (;;) {
        if (sum == 45) return sum;
        sum = sum + 1;
    }
    return 0;
}
