typedef long $score
typedef array 3 named $score $scores
typedef fnptr int int end $unary
func int $twice param int $x return mul $x 2 end
main
  let named $scores $s list 1 2 3 end
  let named $unary $f $twice
  println add index $s 0 index $s 2
  println call $f 21 end
  println sizeofe $s
end
