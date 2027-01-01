/* L4 正例：嵌套 for / while / if 与块语句（预期值 18） */
int main() {
    int i;
    int j;
    int cnt = 0;
    for (i = 0; i < 4; i = i + 1) {
        j = 0;
        while (j < 6) {
            if (j % 2 == 0) {
                if (i != 1) cnt = cnt + 2;
            }
            j = j + 1;
        }
    }
    return cnt;
}
