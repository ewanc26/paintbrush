static var int $calls
let const int $limit 3
func int $next
  static var int $n
  preinc $calls
  return preinc $n
end
main
  while lt call $next end $limit end
  println $calls
  println call $next end
  let const array 2 int $t list 5 6 end
  println index $t 1
end
