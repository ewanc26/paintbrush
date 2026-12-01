#include <stdio.h>
int main(void) {
    for (int i = 0; i < 6; ++i) {
        if (i < 2) {
            puts("low");
        } else {
            if (i < 4) puts("mid");
            else puts("high");
        }
    }
}
