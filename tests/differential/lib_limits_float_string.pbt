extern "limits.h" int $int_max "INT_MAX" end
extern "float.h" double $dbl_eps "DBL_EPSILON" end
extern "string.h" int $slen "strlen" ptr const char end
extern "assert.h" int $check "assert" int end
main
  println $int_max
  println $dbl_eps
  println call $slen "hello" end
  call $check 1 end
  println "ok"
end
