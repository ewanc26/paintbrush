struct $p field int $x field int $y field int $z end
let array none int $global list 4 5 6 end
main
  let structt $p $a list dot $z 3 dot $x 1 end
  let array 6 int $b list at 4 40 at 1 10 11 end
  let array 2 structt $p $c list list 1 2 3 end list dot $y 8 end end
  var array 3 int $zero
  println member $x $a println member $y $a println member $z $a
  for let int $i 0 lt $i 6 preinc $i print index $b $i print ' ' end
  println none
  println member $y index $c 1 println index $zero 2
  println add index $global 2 sizeofe $global
end
