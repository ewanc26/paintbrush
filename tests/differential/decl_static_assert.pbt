static_assert ge sizeof int 2 "int is at least two bytes"
main
  static_assert eq sizeof char 1 "a char is one byte"
  println 1
  println 2
end
