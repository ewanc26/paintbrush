extern "threads.h" int $create "thrd_create" ptr void ptr void ptr void end
extern "threads.h" int $join "thrd_join" thrdt ptr int end
extern "threads.h" int $mtx_init_ "mtx_init" ptr void int end
extern "threads.h" int $mtx_lock_ "mtx_lock" ptr void end
extern "threads.h" int $mtx_unlock_ "mtx_unlock" ptr void end
extern "threads.h" int $mtx_destroy_ "mtx_destroy" ptr void end
extern "threads.h" int $mtx_plain "mtx_plain" end
extern "threads.h" int $cnd_init_ "cnd_init" ptr void end
extern "threads.h" int $cnd_signal_ "cnd_signal" ptr void end
extern "threads.h" int $cnd_wait_ "cnd_wait" ptr void ptr void end
extern "threads.h" int $cnd_destroy_ "cnd_destroy" ptr void end
var mtxt $m
var cndt $c
var int $ready
func int $worker param ptr void $arg
  call $mtx_lock_ addr $m end
  set $ready 1
  call $cnd_signal_ addr $c end
  call $mtx_unlock_ addr $m end
  return 0
end
main
  var thrdt $t
  call $mtx_init_ addr $m $mtx_plain end
  call $cnd_init_ addr $c end
  call $create addr $t $worker null end
  call $mtx_lock_ addr $m end
  while eq $ready 0
    call $cnd_wait_ addr $c addr $m end
  end
  call $mtx_unlock_ addr $m end
  call $join $t null end
  println $ready
  call $cnd_destroy_ addr $c end
  call $mtx_destroy_ addr $m end
end
