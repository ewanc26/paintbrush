extern "stdio.h" int $printf "printf" ptr const char vararg end
func int $sum param int $count vararg
  var valist $ap
  vastart $ap
  var int $total
  for let int $i 0 lt $i $count preinc $i
    opset add $total vaarg $ap int
  end
  vaend $ap
  return $total
end
main
  println call $sum 3 10 20 30 end
  println call $sum 0 end
  println call $sum 2 7 8 end
  call $printf "%d\n" 42 end
end
