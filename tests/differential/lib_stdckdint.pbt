extern "stdckdint.h" int $ckd_add "ckd_add" ptr void int int end
extern "limits.h" int $int_max "INT_MAX" end
main
  var int $r
  println cast int call $ckd_add addr $r 2 3 end
  println $r
  println cast int call $ckd_add addr $r $int_max 1 end
end
