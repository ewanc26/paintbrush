inline func int $twice param int $x return mul 2 $x end
noreturn func void $stop param int $code exit $code end
main
  println call $twice 21 end
  call $stop 0 end
  println 99
end
