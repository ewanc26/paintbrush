extern "setjmp.h" int $setjump "setjmp" ptr void end
extern "setjmp.h" int $longjump "longjmp" ptr void int end
var jmpbuf $env
main
  if eq call $setjump $env end 0
    println "first"
    call $longjump $env 1 end
  end
  println "back"
end
