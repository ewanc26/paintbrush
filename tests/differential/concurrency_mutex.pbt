extern "threads.h" int $create "thrd_create" ptr void ptr void ptr void end
extern "threads.h" int $join "thrd_join" ulong int end
extern "threads.h" int $mtx_init_ "mtx_init" ptr void int end
extern "threads.h" int $mtx_lock_ "mtx_lock" ptr void end
extern "threads.h" int $mtx_unlock_ "mtx_unlock" ptr void end
extern "threads.h" int $mtx_destroy_ "mtx_destroy" ptr void end
extern "threads.h" int $mtx_plain "mtx_plain" end
var ulong $lock
var int $counter
func int $worker param ptr void $arg
  for let int $i 0 lt $i 1000 preinc $i
    call $mtx_lock_ addr $lock end
    preinc $counter
    call $mtx_unlock_ addr $lock end
  end
  return 0
end
main
  var ulong $a
  var ulong $b
  call $mtx_init_ addr $lock $mtx_plain end
  call $create addr $a $worker null end
  call $create addr $b $worker null end
  call $join $a null end
  call $join $b null end
  call $mtx_destroy_ addr $lock end
  println $counter
end
