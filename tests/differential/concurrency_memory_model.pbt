extern "threads.h" int $create "thrd_create" ptr void ptr void ptr void end
extern "threads.h" int $join "thrd_join" thrdt ptr int end
extern "stdatomic.h" int $store "atomic_store_explicit" ptr void int int end
extern "stdatomic.h" int $load "atomic_load_explicit" ptr void int end
extern "stdatomic.h" int $release "memory_order_release" end
extern "stdatomic.h" int $acquire "memory_order_acquire" end
var int $data
var atomic int $ready
func int $writer param ptr void $arg
  set $data 42
  call $store addr $ready 1 $release end
  return 0
end
main
  var thrdt $t
  call $create addr $t $writer null end
  while eq call $load addr $ready $acquire end 0
  end
  println $data
  call $join $t null end
end
