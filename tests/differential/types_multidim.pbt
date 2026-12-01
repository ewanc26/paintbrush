func int $trace param array none array 3 int $m
  let int $t 0
  for let int $i 0 lt $i 3 preinc $i opset add $t index index $m $i $i end
  return $t
end
main
  var array 3 array 3 int $m
  for let int $i 0 lt $i 3 preinc $i
    for let int $j 0 lt $j 3 preinc $j
      set index index $m $i $j add mul $i 10 $j
    end
  end
  println index index $m 2 1
  println call $trace $m end
  let ptr array 3 int $row add $m 1
  println index deref $row 2
  var array 2 array 3 array 4 char $cube
  println sizeofe $cube
end
