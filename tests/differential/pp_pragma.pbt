directive "#pragma STDC FP_CONTRACT OFF"
main
  let double $x 0.5
  println add mul $x 4.0 1.0
end
