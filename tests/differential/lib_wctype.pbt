extern "wctype.h" int $isdigit "iswdigit" int end
main
  println ne call $isdigit 53 end 0
  println ne call $isdigit 120 end 0
end
