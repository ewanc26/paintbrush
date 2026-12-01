main
  for let int $i -2 le $i 2 preinc $i
    println cond lt $i 0 "neg" cond gt $i 0 "pos" "zero"
  end
end
