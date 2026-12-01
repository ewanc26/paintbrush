extern "errno.h" int $err "errno" end
extern "stdlib.h" long $strtol "strtol" ptr const char ptr void int end
extern "errno.h" int $erange "ERANGE" end
main
  set $err 0
  call $strtol "99999999999999999999999" null 10 end
  println eq $err $erange
  println $err
end
