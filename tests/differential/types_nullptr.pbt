main
  let int $x 5
  let ptr int $p nullptr
  let ptr int $q addr $x
  println eq $p nullptr
  println eq $q nullptr
  println deref $q
end
