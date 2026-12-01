#include <signal.h>
#include <stdio.h>
int main(void) {
    signal(SIGUSR1, SIG_IGN);
    printf("%d\n", raise(SIGUSR1) == 0);
    return 0;
}
