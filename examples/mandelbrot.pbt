; The Mandelbrot set, printed as text. Each point is shaded by how many steps
; it takes to escape, out to sixty.
func int $escape param double $cr param double $ci
  let double $zr 0.0
  let double $zi 0.0
  let int $k 0
  while land lt $k 60 lt add mul $zr $zr mul $zi $zi 4.0
    let double $t add sub mul $zr $zr mul $zi $zi $cr
    set $zi add mul 2.0 mul $zr $zi $ci
    set $zr $t
    preinc $k
  end
  return $k
end

main
  for let int $y 0 lt $y 24 preinc $y
    for let int $x 0 lt $x 64 preinc $x
      let double $cr add -2.1 mul div cast double $x 64.0 2.7
      let double $ci add -1.2 mul div cast double $y 24.0 2.4
      let int $k call $escape $cr $ci end
      print cast char index " .:-=+*#%@" div mul $k 9 60
    end
    println none
  end
end
