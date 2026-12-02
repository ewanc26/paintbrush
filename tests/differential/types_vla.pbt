main
  let int $n 4
  var array $n int $a
  for let int $i 0 lt $i $n preinc $i
    set index $a $i mul $i $i
  end
  println index $a 3
  println div sizeofe $a sizeofe index $a 0
end
