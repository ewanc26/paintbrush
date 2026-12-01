noreturn func void $stop param int $code exit $code end
main
  println 7
  call $stop 0 end
  println 99
end
