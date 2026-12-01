main
  println cast int 3.9 println cast int -3.9
  println div cast double 7 2
  println cast uchar -1
  println cast float 16777217
  println cast char 90
  let double $d 2.5
  let ptr void $v addr $d
  println deref cast ptr double $v
  println cast bool 42
end
