#include <stdio.h>
#include <wchar.h>
int main(void) {
    printf("%zu\n", wcslen(L"hello"));
    return 0;
}
