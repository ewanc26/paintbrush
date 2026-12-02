main
  directive "#define LEVEL 2"
  directive "#if LEVEL > 1"
  println 1
  directive "#else"
  println 0
  directive "#endif"
end
