func bool $noisy println "no" return true end
main
  let bool $t true
  let bool $f cast bool 0
  println $t println $f println land $t $f println lor $t $f println not $f
  println div -7 2 println mod -7 2 println add $t $t
  println land false call $noisy end
  println lor true call $noisy end
end
