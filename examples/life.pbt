; Conway's Game of Life on a 16 by 16 torus. A glider crosses the board, and
; each generation is printed as text.
var array 16 array 16 int $grid
var array 16 array 16 int $next

func int $wrap param int $v
  return mod add $v 16 16
end

func int $neighbours param int $y param int $x
  let int $count 0
  for let int $dy -1 le $dy 1 preinc $dy
    for let int $dx -1 le $dx 1 preinc $dx
      if lor ne $dy 0 ne $dx 0
        opset add $count index index $grid call $wrap add $y $dy end call $wrap add $x $dx end
      end
    end
  end
  return $count
end

func void $step
  for let int $y 0 lt $y 16 preinc $y
    for let int $x 0 lt $x 16 preinc $x
      let int $n call $neighbours $y $x end
      let int $alive index index $grid $y $x
      set index index $next $y $x cond lor eq $n 3 land eq $alive 1 eq $n 2 1 0
    end
  end
  for let int $y 0 lt $y 16 preinc $y
    for let int $x 0 lt $x 16 preinc $x
      set index index $grid $y $x index index $next $y $x
    end
  end
end

func void $show param int $generation
  print "generation " println $generation
  for let int $y 0 lt $y 16 preinc $y
    for let int $x 0 lt $x 16 preinc $x
      print cast char cond index index $grid $y $x 35 46
    end
    println none
  end
end

main
  ; a glider heading down and to the right
  set index index $grid 1 2 1
  set index index $grid 2 3 1
  set index index $grid 3 1 1
  set index index $grid 3 2 1
  set index index $grid 3 3 1
  for let int $g 0 lt $g 4 preinc $g
    call $show $g end
    call $step end
  end
end
