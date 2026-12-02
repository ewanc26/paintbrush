extern "complex.h" double $imag "cimag" complex end
extern "complex.h" double $magnitude "cabs" complex end
main
  let complex $z cast complex 2.5
  println call $imag $z end
  println call $magnitude $z end
end
