; A spinning, orbit-lit torus, computed live in single precision and streamed
; as the vertex protocol read by host/donut_host.c. It mirrors doughnut.c
; operation for operation, so the stream matches the other engines byte for byte.
extern "math.h" float $sin "sinf" float end
extern "math.h" float $cos "cosf" float end
extern "math.h" float $sqrt "sqrtf" float end

struct $vec field float $x field float $y field float $z end

; rotate about X, then Y, then Z
func structt $vec $rotate param structt $vec $p param float $az
  let float $ca call $cos 0.5f end
  let float $sa call $sin 0.5f end
  let float $y1 sub mul member $y $p $ca mul member $z $p $sa
  let float $z1 add mul member $y $p $sa mul member $z $p $ca
  let float $x2 add mul member $x $p $ca mul $z1 $sa
  let float $z2 add mul neg member $x $p $sa mul $z1 $ca
  var structt $vec $r
  set member $x $r sub mul $x2 call $cos $az end mul $y1 call $sin $az end
  set member $y $r add mul $x2 call $sin $az end mul $y1 call $cos $az end
  set member $z $r $z2
  return $r
end

func float $turn param int $step param int $steps
  return mul mul div cast float $step $steps 2.0f 3.14159265358979323846
end

func void $vertex param int $i param int $j param float $az param structt $vec $lamp
  let float $u call $turn $i 50 end
  let float $v call $turn $j 30 end
  let float $cu call $cos $u end
  let float $su call $sin $u end
  let float $cv call $cos $v end
  let float $sv call $sin $v end
  let float $ring add 2.0f mul 0.8f $cv
  let structt $vec $base list mul $ring $cu mul $ring $su mul 0.8f $sv end
  let structt $vec $normal list mul $cv $cu mul $cv $su $sv end
  let structt $vec $pos call $rotate $base $az end
  let structt $vec $n call $rotate $normal $az end

  let float $dx sub member $x $lamp member $x $pos
  let float $dy sub member $y $lamp member $y $pos
  let float $dz sub member $z $lamp member $z $pos
  let float $dist call $sqrt add add mul $dx $dx mul $dy $dy mul $dz $dz end
  if gt $dist 1e-5f
    opset div $dx $dist
    opset div $dy $dist
    opset div $dz $dist
  end
  let float $light add add mul member $x $n $dx mul member $y $n $dy mul member $z $n $dz
  if lt $light 0.08f set $light 0.08f end
  opset div $light add 1.0f mul 0.04f $dist

  let float $w add member $z $pos 5.0f
  println add mul div member $x $pos $w 500.0f 400.0f
  println add mul div member $y $pos $w 500.0f 300.0f
  println $w
  println $light
end

main
  let float $az 0.0f
  let float $orbit 0.0f
  for let int $frame 0 lt $frame 60 preinc $frame
    opset add $orbit 0.025f            ; the light moves before each frame
    let structt $vec $lamp list
      mul call $cos $orbit end 4.5f
      mul call $sin $orbit end 4.5f
      mul call $sin mul $orbit 0.7f end 2.5f
    end
    println "F"
    for let int $i 0 lt $i 50 preinc $i
      for let int $j 0 lt $j 30 preinc $j
        call $vertex $i $j $az $lamp end
      end
    end
    println "S"
    opset add $az 0.003f               ; the torus turns after each frame
  end
end
