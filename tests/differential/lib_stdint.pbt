main
  let u8t $a 250
  opset add $a 10
  println cast int $a
  let i32t $b cast i32t -7
  println cast int $b
  let i64t $c 1
  opset shl $c 40
  println cast llong $c
  println cast int sizeof u16t
end
