; copy standard input to standard output
main
  var int $c
  while ne set $c readchar -1
    print cast char $c
  end
end
