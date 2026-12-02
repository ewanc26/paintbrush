; A maze, built and solved. A depth-first carve with a seeded generator makes a
; perfect maze of 15 by 9 cells. A breadth-first search then finds the route
; from the top left to the bottom right, which is drawn with stars.
var uint $rng
var array 19 array 31 int $grid     ; 1 is floor, 0 is wall
var array 9 array 15 int $seen      ; cells already carved
var array 135 int $stack
var int $sp
var array 19 array 31 int $mark
var array 589 int $parent
var array 589 int $queue
var array 19 array 31 int $on       ; the route

func uint $random param uint $n
  set $rng add mul $rng 1103515245 12345
  return mod shr $rng 16 $n
end

func int $inside param int $x param int $y
  return land land ge $x 0 lt $x 15 land ge $y 0 lt $y 9
end

; Carves passages from the top left cell, always moving to a random unvisited
; neighbour and backtracking when there are none.
func void $carve
  let array 4 int $dx list -1 1 0 0 end
  let array 4 int $dy list 0 0 -1 1 end
  let array 4 int $pick list 0 0 0 0 end
  set index index $seen 0 0 1
  set index index $grid 1 1 1
  set index $stack 0 0
  set $sp 1
  while gt $sp 0
    let int $cur index $stack sub $sp 1
    let int $cx mod $cur 15
    let int $cy div $cur 15
    let int $options 0
    for let int $d 0 lt $d 4 preinc $d
      let int $nx add $cx index $dx $d
      let int $ny add $cy index $dy $d
      if land call $inside $nx $ny end eq index index $seen $ny $nx 0
        set index $pick $options $d
        opset add $options 1
      end
    end
    if eq $options 0
      opset sub $sp 1
    else
      let int $d index $pick cast int call $random $options end
      let int $nx add $cx index $dx $d
      let int $ny add $cy index $dy $d
      set index index $seen $ny $nx 1
      set index index $grid add mul 2 $ny 1 add mul 2 $nx 1 1
      set index index $grid add add $cy $ny 1 add add $cx $nx 1 1
      set index $stack $sp add mul $ny 15 $nx
      opset add $sp 1
    end
  end
end

; Breadth-first search over the floor, then marks the route back from the
; bottom right corner.
func void $solve
  let array 4 int $dr list -1 1 0 0 end
  let array 4 int $dc list 0 0 -1 1 end
  set index index $mark 1 1 1
  set index $queue 0 32
  let int $head 0
  let int $tail 1
  while lt $head $tail
    let int $p index $queue $head
    opset add $head 1
    let int $r div $p 31
    let int $c mod $p 31
    for let int $d 0 lt $d 4 preinc $d
      let int $nr add $r index $dr $d
      let int $nc add $c index $dc $d
      if land eq index index $grid $nr $nc 1 eq index index $mark $nr $nc 0
        set index index $mark $nr $nc 1
        set index $parent add mul $nr 31 $nc $p
        set index $queue $tail add mul $nr 31 $nc
        opset add $tail 1
      end
    end
  end

  let int $at add mul 17 31 29
  set index index $on 17 29 1
  while ne $at 32
    set $at index $parent $at
    set index index $on div $at 31 mod $at 31 1
  end
end

func void $draw
  for let int $r 0 lt $r 19 preinc $r
    for let int $c 0 lt $c 31 preinc $c
      print cast char cond eq index index $on $r $c 1 42 cond eq index index $grid $r $c 1 32 35
    end
    println none
  end
end

main
  set $rng 2024
  call $carve end
  call $solve end
  call $draw end
end
