directive "static const unsigned char blob[] = {"
directive "#embed \"pp_embed.bin\""
directive "};"
main
  directive "printf(\"%zu\\n\", sizeof blob);"
  directive "printf(\"%d\\n\", blob[1]);"
end
