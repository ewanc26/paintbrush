func void $hello println "hello" return none end
func double $mix param int $a param double $b return add $a $b end
func int $forward
  return call $later 20 end
end
func int $later param int $x return add $x 1 end
main
  call $hello end
  println call $mix 2 0.5 end
  println call $forward end
  return 0
end
