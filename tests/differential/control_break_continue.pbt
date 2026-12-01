main
  for let int $i 0 none preinc $i
    if eq mod $i 2 0 continue end
    if gt $i 9 break end
    switch $i case 3 continue case 5 break end
    println $i
  end
end
