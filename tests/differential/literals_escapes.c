#include <stdio.h>
int main(void) {
    fputs("tab\there\n", stdout);
    fputs("quote\" back\\ q? ?\?= \x41\102\n", stdout);
    fputs("\303\251 \303\251 \360\237\216\250\r\a\b\f\v\n", stdout);
}
