union $word field uint $all field array 4 uchar $b end
main
  var uniont $word $w
  set member $all $w 0x01010101u
  println index member $b $w 2
  set index member $b $w 0 0
  set index member $b $w 1 0
  set index member $b $w 2 0
  set index member $b $w 3 0
  println member $all $w
  println sizeof uniont $word
end
