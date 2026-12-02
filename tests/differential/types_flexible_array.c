#include <stdio.h>
#include <stdlib.h>
struct buf { int len; int data[]; };
int main(void) {
    struct buf *b = malloc(sizeof(struct buf) + 3 * sizeof(int));
    b->len = 3;
    for (int i = 0; i < 3; i++) b->data[i] = i + 10;
    printf("%d\n", b->data[2]);
    printf("%d\n", (int)sizeof(struct buf));
    free(b);
    return 0;
}
