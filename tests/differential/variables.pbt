var int $total
main
  println $total
  var int $x
  set $x 5
  let int $y set $total add $x 2
  println $x println $y println $total
  block let int $x 100 println $x end
  println $x
  exit 3
end
