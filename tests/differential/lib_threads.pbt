extern "threads.h" int $create "thrd_create" ptr void ptr void ptr void end
extern "threads.h" int $join "thrd_join" ulong int end
var atomic int $counter
func int $worker param ptr void $arg
  for let int $i 0 lt $i 1000 preinc $i
    preinc $counter
  end
  return 0
end
main
  var ulong $a
  var ulong $b
  call $create addr $a $worker null end
  call $create addr $b $worker null end
  call $join $a null end
  call $join $b null end
  println $counter
end
