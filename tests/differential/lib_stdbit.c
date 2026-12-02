#include <stdbit.h>
#include <stdio.h>
int main(void) {
    printf("%u\n", stdc_count_ones(7u));
    printf("%u\n", stdc_leading_zeros(1u));
    printf("%u\n", stdc_bit_width(255u));
    printf("%d\n", stdc_has_single_bit(16u));
    return 0;
}
