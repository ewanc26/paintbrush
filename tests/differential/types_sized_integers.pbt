main
  let schar $sc cast schar 200
  let uchar $uc cast uchar 300
  let short $s cast short 70000
  let ushort $us cast ushort -1
  let uint $u cast uint -1
  let long $l 123456789
  let ulong $ul cast ulong 77
  let llong $ll 9000000000000LL
  let ullong $ull 18446744073709551615ULL
  println $sc println $uc println $s println $us println $u
  println $l println $ul println $ll println $ull
  println add $u 2
end
