#include <stdio.h>
static const unsigned char blob[] = {
#embed "pp_embed.bin"
};
int main(void) {
    printf("%zu\n", sizeof blob);
    printf("%d\n", blob[1]);
    return 0;
}
