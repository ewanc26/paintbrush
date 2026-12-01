extern "time.h" long $wall_clock "time" ptr void end
main
  let long $now call $wall_clock null end
  println gt $now 1000000000
end
