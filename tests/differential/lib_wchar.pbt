extern "wchar.h" ulong $wlen "wcslen" ptr void end
main
  println call $wlen wstr "hello" end
end
