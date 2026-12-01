var volatile int $ticks
func void $copy param restrict ptr int $dst param restrict ptr const int $src
  set deref $dst deref $src
end
main
  set $ticks 3
  preinc $ticks
  println $ticks
  let int $a 5
  var int $b
  call $copy addr $b addr $a end
  println $b
  let volatile int $v 7
  println $v
end
