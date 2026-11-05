$pairs = @{
  "1" = '{"type":"string"}',  '"hi"'
  "2" = '{"type":"string"}',  '42'
  "3" = '{"type":"number"}',  '3.14'
  "4" = '{"type":"boolean"}', 'true'
  "5" = '{"type":"boolean"}', 'false'
  "6" = '{"type":"array"}',   '{}'
}
foreach ($k in $pairs.Keys) {
  Set-Content -Path "s$k.json" -Value $pairs[$k][0] -Encoding Ascii
  Set-Content -Path "d$k.json" -Value $pairs[$k][1] -Encoding Ascii
}
dir *.json
