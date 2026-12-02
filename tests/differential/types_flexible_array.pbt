extern "stdlib.h" ptr void $malloc "malloc" ulong end
extern "stdlib.h" int $free "free" ptr void end
struct $buf field int $len field array none int $data end
main
  let ptr structt $buf $b cast ptr structt $buf call $malloc add sizeof structt $buf mul 3 sizeof int end
  set arrow $len $b 3
  for let int $i 0 lt $i 3 preinc $i
    set index member $data deref $b $i add $i 10
  end
  println index member $data deref $b 2
  println cast int sizeof structt $buf
  call $free $b end
end
