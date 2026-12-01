main
  var atomic int $counter
  preinc $counter
  opset add $counter 4
  println $counter
  let ptr atomic int $p addr $counter
  set deref $p 9
  println $counter
end
