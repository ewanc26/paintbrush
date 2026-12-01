main
  var int $a
  var int $b
  println comma set $a 3 add $a 4
  for comma set $a 0 set $b 10 lt $a $b comma preinc $a predec $b end
  println $a println $b
end
