func void $pick param int $n
  switch $n
    case 1 println "one" break
    case 2 println "two"
    case 3 println "two or three" break
    default println "other"
  end
end
main
  for let int $i 0 lt $i 5 preinc $i call $pick $i end end
end
