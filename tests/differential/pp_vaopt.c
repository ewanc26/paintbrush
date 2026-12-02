#include <stdio.h>
#define LOG(fmt, ...) printf(fmt __VA_OPT__(,) __VA_ARGS__)
int main(void) {
    LOG("hello\n");
    LOG("%d\n", 3);
    return 0;
}
