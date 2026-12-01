extern "fenv.h" int $getround "fegetround" end
extern "fenv.h" int $tonearest "FE_TONEAREST" end
main
  println eq call $getround end $tonearest
end
