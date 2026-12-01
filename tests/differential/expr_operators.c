#include <stdio.h>
#define P(e) printf("%d\n", (e))
int main(void) {
    int a = 29, b = 5;
    P(a+b); P(a-b); P(a*b); P(a/b); P(a%b); P(a<<b); P(a>>2); P(a&b); P(a|b); P(a^b);
    P(~a); P(-a); P(+a); P(a==b); P(a!=b); P(a<b); P(a>b); P(a<=a); P(b>=a);
}
