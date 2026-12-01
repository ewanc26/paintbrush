func void $sort param ptr int $a param int $n
  for let int $i 0 lt $i $n preinc $i
    for let int $j add $i 1 lt $j $n preinc $j
      if lt index $a $j index $a $i
        let int $t index $a $i
        set index $a $i index $a $j
        set index $a $j $t
      end
    end
  end
end
main
  let array 6 int $a list 5 2 9 1 5 6 end
  call $sort $a 6 end
  for let int $i 0 lt $i 6 preinc $i println index $a $i end
end
