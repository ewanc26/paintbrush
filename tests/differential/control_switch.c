#include <stdio.h>
int main(void) {
    for (int i = 0; i < 5; ++i)
        switch (i) {
            case 1: puts("one"); break;
            case 2: puts("two"); /* fall through */
            case 3: puts("two or three"); break;
            default: puts("other");
        }
}
