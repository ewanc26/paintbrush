extern "locale.h" int $lc_all "LC_ALL" end
extern "locale.h" ptr char $setloc "setlocale" int ptr const char end
main
  println ne call $setloc $lc_all "C" end null
end
