directive "#define LOG(fmt, ...) printf(fmt __VA_OPT__(,) __VA_ARGS__)"
main
  directive "LOG(\"hello\\n\");"
  directive "LOG(\"%d\\n\", 3);"
end
