/* L4 正例：if / else / else if 与悬空 else（预期值 12） */
int main() {
    int x = 0;
    int a = 1;
    int b = 0;
    if (a)
        if (b)
            x = 1;
        else
            x = 2;
    if (x == 1) {
        x = 100;
    } else if (x == 2) {
        x = x + 10;
    } else {
        x = 200;
    }
    return x;
}
