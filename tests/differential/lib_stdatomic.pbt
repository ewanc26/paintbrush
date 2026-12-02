directive "#include <stdatomic.h>"
main
  directive "atomic_int counter = 0;"
  directive "atomic_fetch_add(&counter, 5);"
  directive "printf(\"%d\\n\", (int)counter);"
end
