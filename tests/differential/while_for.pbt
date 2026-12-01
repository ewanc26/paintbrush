main
  let int $n 27
  let int $steps 0
  while ne $n 1
    set $n cond mod $n 2 add mul 3 $n 1 div $n 2
    preinc $steps
  end
  println $steps
  let int $sum 0
  for let int $i 1 le $i 100 preinc $i opset add $sum $i end
  println $sum
end
