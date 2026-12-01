main
  let llong $n readint
  let double $d readnum
  println $n println $d
  var int $c
  while ne set $c readchar -1 print cast char $c end
  println ateof
end
