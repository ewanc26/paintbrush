extern "threads.h" int $create "thrd_create" ptr void ptr void ptr void end
extern "threads.h" int $join "thrd_join" thrdt ptr int end
threadlocal static let int $count 5
func int $worker param ptr void $arg
  for let int $i 0 lt $i 1000 preinc $i
    preinc $count
  end
  return $count
end
main
  var thrdt $a
  var thrdt $b
  var int $ra
  var int $rb
  call $create addr $a $worker null end
  call $create addr $b $worker null end
  call $join $a addr $ra end
  call $join $b addr $rb end
  println add $ra $rb
  println $count
end
