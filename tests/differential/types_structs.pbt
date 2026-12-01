struct $point field int $x field int $y end
struct $rect field structt $point $min field structt $point $max end
struct $node field int $v field ptr structt $node $next end
func structt $point $move param structt $point $p param int $d
  opset add member $x $p $d
  return $p
end
main
  let structt $rect $r list list 0 0 end list 3 4 end end
  let structt $point $q call $move member $max $r 10 end
  println member $x $q println member $x member $max $r
  let ptr structt $point $pp addr $q
  set arrow $y $pp 99
  println member $y $q
  let structt $node $b list 2 null end
  let structt $node $a list 1 addr $b end
  println arrow $v member $next $a
  set $b $a
  println member $v $b
end
