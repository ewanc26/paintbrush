alignas 64 static var int $table
main
  alignas 32 var char $buffer
  println alignof double
  println alignof char
  println eq mod cast ulong addr $buffer 32 0
  println eq mod cast ulong addr $table 64 0
  println alignof int
end
