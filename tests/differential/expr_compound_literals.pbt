struct $pt field int $x field int $y end
func int $sum param structt $pt $p return add member $x $p member $y $p end
main
  println call $sum compound structt $pt list 3 4 end end
  println index compound array none int list 5 6 7 end 2
  let ptr int $a compound array none int list 5 6 7 end
  println index $a 1
end
