func int $add2 param int $a param int $b return add $a $b end
func int $mul2 param int $a param int $b return mul $a $b end
func int $apply param fnptr int int int end $f param int $x
  return callp $f $x $x end
end
func fnptr int int int end $choose param int $n return cond $n $mul2 $add2 end
main
  let array 2 fnptr int int int end $ops list $add2 $mul2 end
  for let int $i 0 lt $i 2 preinc $i println callp index $ops $i 6 7 end end
  println call $apply $mul2 9 end
  println callp call $choose 0 end 2 3 end
  println callp deref $add2 1 1 end
end
