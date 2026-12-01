#include <stdio.h>
int main(void) {
    for (int i = 0;; ++i) {
        if (i % 2 == 0) continue;
        if (i > 9) break;
        switch (i) { case 3: continue; case 5: break; }
        printf("%d\n", i);
    }
}
