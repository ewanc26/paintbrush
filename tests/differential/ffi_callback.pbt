; C calls back into Paintbrush: qsort receives a Paintbrush comparator as a
; function pointer and invokes it.
extern "stdlib.h" void $qsort "qsort" ptr void ulong ulong fnptr int ptr const void ptr const void end end

func int $descending param ptr const void $a param ptr const void $b
  let int $x deref cast ptr const int $a
  let int $y deref cast ptr const int $b
  return cond gt $x $y -1 cond lt $x $y 1 0
end

main
  let array 5 int $v list 3 1 4 1 5 end
  call $qsort $v 5 sizeof int $descending end
  for let int $i 0 lt $i 5 preinc $i
    println index $v $i
  end
end
