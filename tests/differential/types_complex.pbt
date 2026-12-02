extern "complex.h" double $real "creal" complex end
main
  let complex $z cast complex 2.0
  set $z mul $z 2.0
  println call $real $z end
end
