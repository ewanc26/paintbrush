; Sorts integers with the C library's qsort. The comparator is a Paintbrush
; function, handed to C as a function pointer and called back by qsort.
; Input: a count, then that many integers.
extern "stdlib.h" void $qsort "qsort" ptr void ulong ulong fnptr int ptr void ptr void end end

func int $compare param ptr const void $a param ptr const void $b
  let llong $x deref cast ptr llong $a
  let llong $y deref cast ptr llong $b
  return cond lt $x $y -1 cond gt $x $y 1 0
end

var array 256 llong $values

main
  let int $n readint
  for let int $i 0 lt $i $n preinc $i
    set index $values $i readint
  end
  call $qsort $values $n sizeof llong $compare end
  print "sorted:" println none
  for let int $i 0 lt $i $n preinc $i
    print " " print index $values $i
  end
  println none
end
