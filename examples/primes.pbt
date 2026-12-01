main
  var array 200 bool $composite
  for let int $i 2 lt $i 200 preinc $i
    if not index $composite $i
      println $i
      for let int $m mul $i $i lt $m 200 opset add $m $i
        set index $composite $m true
      end
    end
  end
end
