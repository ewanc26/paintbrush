main
  for let int $i 1 le $i 100 preinc $i
    if eq mod $i 15 0 println "FizzBuzz"
    else if eq mod $i 3 0 println "Fizz"
    else if eq mod $i 5 0 println "Buzz"
    else println $i
    end end end
  end
end
