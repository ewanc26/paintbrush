extern "uchar.h" ulong $c16 "c16rtomb" ptr char int ptr void end
main
  var array 8 char $s
  println call $c16 $s 65 null end
  println cast int index $s 0
end
