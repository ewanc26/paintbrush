main
  let ptr const char $s "paint"
  let array none char $b "brush"
  print $s println $b
  set index $b 0 'B'
  println $b
  println index $s 1
  var int $n
  for set $n 0 index $s $n preinc $n end
  println $n
  println "" println "100% %s"
end
