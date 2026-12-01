; A module: declarations only, no main. Importing it adds these to the program.
struct $pair field int $a field int $b end
func int $twice param int $x return mul 2 $x end
func int $sum_pair param structt $pair $p return add member $a $p member $b $p end
