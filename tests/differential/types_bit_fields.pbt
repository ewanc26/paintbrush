struct $flags field uint $a bits 3 field uint $b bits 5 field int $c bits 4 end
main
  var structt $flags $f
  set member $a $f 9
  println member $a $f
  set member $b $f 31
  println member $b $f
  set member $c $f -3
  println member $c $f
end
