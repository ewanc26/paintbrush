extern "math.h" double $hypot "hypot" double double end
extern "math.h" double $cbrt "cbrt" double end
extern "ffi_user_helper.c" double $scale "scalek" double double end
extern "ctype.h" int $upper "toupper" int end
main
  println call $hypot 3 4 end
  println call $cbrt 8 end
  println call $scale 3 4 end
  println cast char call $upper 'q' end
end
