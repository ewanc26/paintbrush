extern "stdatomic.h" int $int_lock_free "ATOMIC_INT_LOCK_FREE" end
main
  println eq $int_lock_free 2
end
