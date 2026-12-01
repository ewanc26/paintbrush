func ullong $factorial param int $n
  return cond le $n 1 1ULL mul $n call $factorial sub $n 1 end
end
main
  for let int $n 0 le $n 20 preinc $n
    print $n print "! = " println call $factorial $n end
  end
end
