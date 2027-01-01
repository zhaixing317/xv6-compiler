/* L4 负例：for 少分号（预期报 expected ';' 且不产出 .s） */
int main() {
    int i;
    for (i = 0; i < 5) i = i + 1;
    return i;
}
