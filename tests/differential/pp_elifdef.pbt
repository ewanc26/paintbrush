main
  directive "#define FEATURE"
  directive "#ifdef MISSING"
  println 1
  directive "#elifdef FEATURE"
  println 2
  directive "#else"
  println 3
  directive "#endif"
end
