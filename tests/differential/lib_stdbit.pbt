extern "stdbit.h" uint $count_ones "stdc_count_ones" uint end
extern "stdbit.h" uint $leading_zeros "stdc_leading_zeros" uint end
extern "stdbit.h" uint $bit_width "stdc_bit_width" uint end
extern "stdbit.h" int $single_bit "stdc_has_single_bit" uint end
main
  println call $count_ones cast uint 7 end
  println call $leading_zeros cast uint 1 end
  println call $bit_width cast uint 255 end
  println call $single_bit cast uint 16 end
end
