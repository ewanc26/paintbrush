main
  let float $f 0.1f
  let double $d 0.1
  let ldouble $l 2.5L
  println $f println $d println eq cast double $f $d
  println div 7.0 2 println mul $l 4 println 1e100
end
