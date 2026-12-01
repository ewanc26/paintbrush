func bool $is_even param int $n return cond eq $n 0 true call $is_odd sub $n 1 end end
func bool $is_odd param int $n return cond eq $n 0 false call $is_even sub $n 1 end end
func llong $fact param int $n return cond le $n 1 1LL mul $n call $fact sub $n 1 end end
main
  println call $fact 15 end
  println call $is_even 10 end
end
