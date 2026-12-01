extern "stdatomic.h" int $fence "atomic_thread_fence" int end
extern "stdatomic.h" int $seq_cst "memory_order_seq_cst" end
main
  call $fence $seq_cst end
  println 1
end
