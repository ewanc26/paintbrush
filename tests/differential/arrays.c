#include <stdio.h>
static void sort(int *a, int n) {
    for (int i = 0; i < n; ++i)
        for (int j = i + 1; j < n; ++j)
            if (a[j] < a[i]) {
                int t = a[i];
                a[i] = a[j];
                a[j] = t;
            }
}
int main(void) {
    int a[6] = {5, 2, 9, 1, 5, 6};
    sort(a, 6);
    for (int i = 0; i < 6; ++i) printf("%d\n", a[i]);
}
