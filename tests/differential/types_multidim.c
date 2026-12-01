#include <stdio.h>
static int trace(int m[][3]) { int t = 0; for (int i = 0; i < 3; ++i) t += m[i][i]; return t; }
int main(void) {
    int m[3][3];
    for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j) m[i][j] = i * 10 + j;
    printf("%d\n%d\n", m[2][1], trace(m));
    int (*row)[3] = m + 1;
    printf("%d\n", (*row)[2]);
    char cube[2][3][4];
    printf("%d\n", (int)sizeof cube);
}
