#include <stdio.h>
struct s { char c; int i; };
int main(void) {
    short a[10];
    printf("%zu\n%zu\n%zu\n%zu\n", sizeof(char), sizeof(int), sizeof(double), sizeof(void *));
    printf("%zu\n%zu\n%zu\n%zu\n", sizeof(struct s), sizeof a, sizeof a / sizeof a[0], sizeof(int[3][4]));
}
