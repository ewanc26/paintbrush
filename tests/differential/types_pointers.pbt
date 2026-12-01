var int $g
var ptr int $gp
func void $swap param ptr int $a param ptr int $b
  let int $t deref $a
  set deref $a deref $b
  set deref $b $t
end
main
  let int $x 1
  let int $y 2
  call $swap addr $x addr $y end
  println $x println $y
  let array 5 int $a list 10 20 30 40 50 end
  let ptr int $p $a
  preinc $p
  println deref $p println deref add $p 2 println sub add $p 3 $p
  set $gp addr $g
  set deref $gp 9
  println $g
  let ptr ptr int $pp addr $p
  println deref deref $pp
  let ptr const int $pc addr $x
  let const ptr int $cp addr $y
  set deref $cp 77
  println deref $pc println $y
  println eq $gp null
end
