main
  for let int $i 0 lt $i 6 preinc $i
    if lt $i 2 println "low"
    else if lt $i 4 println "mid" else println "high" end
    end
  end
end
