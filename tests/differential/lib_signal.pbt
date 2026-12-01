extern "signal.h" int $install "signal" int ptr void end
extern "signal.h" int $raise "raise" int end
extern "signal.h" int $usr1 "SIGUSR1" end
extern "signal.h" ptr void $ignore "SIG_IGN" end
main
  call $install $usr1 $ignore end
  println eq call $raise $usr1 end 0
end
