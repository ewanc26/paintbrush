; A Brainfuck interpreter. It reads a Brainfuck program from standard input,
; pairs its brackets in a jump table, then runs it on a 30000-cell tape.
var array 65536 int $prog
var array 65536 int $jump
var array 1024 int $stack
var array 30000 uchar $tape

main
  let int $n 0
  let int $c 0
  while ne set $c readchar -1
    set index $prog $n $c
    opset add $n 1
  end

  ; pair every '[' with its ']' in both directions
  let int $sp 0
  let int $open 0
  for let int $i 0 lt $i $n preinc $i
    switch index $prog $i
      case '['
        set index $stack $sp $i
        opset add $sp 1
        break
      case ']'
        opset sub $sp 1
        set $open index $stack $sp
        set index $jump $open $i
        set index $jump $i $open
        break
    end
  end

  let int $pc 0
  let int $ptr 0
  while lt $pc $n
    switch index $prog $pc
      case '>'
        opset add $ptr 1
        break
      case '<'
        opset sub $ptr 1
        break
      case '+'
        opset add index $tape $ptr 1
        break
      case '-'
        opset sub index $tape $ptr 1
        break
      case '.'
        print cast char index $tape $ptr
        break
      case ','
        set index $tape $ptr cast uchar readchar
        break
      case '['
        if not index $tape $ptr
          set $pc index $jump $pc
        end
        break
      case ']'
        if index $tape $ptr
          set $pc index $jump $pc
        end
        break
    end
    opset add $pc 1
  end
end
