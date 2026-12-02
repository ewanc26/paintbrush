; Reads "name,score" lines from standard input and prints a summary: how many
; records there were, their total and average score, and the best one.
; A final line without a newline still counts.
var array 64 char $name
var array 64 char $best
var int $length
var int $field
var llong $score
var llong $total
var llong $top
var int $count

; Ends the current record, keeping it if its score is the best so far.
func void $finish
  if eq $length 0 return none end
  set index $name $length 0
  opset add $count 1
  opset add $total $score
  if gt $score $top
    set $top $score
    for let int $i 0 le $i $length preinc $i
      set index $best $i index $name $i
    end
  end
  set $length 0
  set $field 0
  set $score 0
end

main
  set $top -1
  let int $c 0
  while ne set $c readchar -1
    if eq $c 10
      call $finish end
    else if eq $c 44
      set $field 1
    else if eq $field 0
      if lt $length 63
        set index $name $length $c
        opset add $length 1
      end
    else if land ge $c 48 le $c 57
      set $score add mul $score 10 sub $c 48
    end end end end
  end
  call $finish end

  print "records: " println $count
  print "total: " println $total
  if gt $count 0
    print "average: " println div $total $count
  end
  print "best: " print $best print " (" print $top println ")"
end
