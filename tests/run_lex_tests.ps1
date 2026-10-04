# Spusteni: powershell -File tests\run_lex_tests.ps1 [-Lenient]
param([switch]$Lenient, [string]$Bin = '.\ifj26.exe')
Set-Location (Join-Path $PSScriptRoot '..')
$dir = '.\tests\lex'
if (-not (Test-Path $Bin)) { Write-Error "Binarka $Bin neexistuje. Nejdriv make."; exit 99 }

# Pozor: "Get-Content f | program" v PowerShellu meni konce radku na CRLF
# a rozbiji testy. Proto presmerovani pres cmd, ktere posle soubor bajt po bajtu.
function Run($f) { cmd /c "`"$Bin`" < `"$f`" > nul 2>&1"; return $LASTEXITCODE }

$pass = 0; $fail = 0
Get-ChildItem "$dir\err" -Filter *.ifj26 | ForEach-Object {
  $c = Run $_.FullName
  if ($c -eq 1) { "PASS err/$($_.Name)"; $pass++ } else { "FAIL err/$($_.Name) -> $c (ocekavano 1)"; $fail++ }
}
Get-ChildItem "$dir\ok" -Filter *.ifj26 | ForEach-Object {
  $c = Run $_.FullName
  $good = if ($Lenient) { $c -ne 1 } else { $c -eq 0 }
  if ($good) { "PASS ok/$($_.Name) -> $c"; $pass++ } else { "FAIL ok/$($_.Name) -> $c"; $fail++ }
}
"--- sporne (jen informativne) ---"
Get-ChildItem "$dir\sporne" -Filter *.ifj26 | ForEach-Object {
  "INFO sporne/$($_.Name) -> $(Run $_.FullName)   $(Get-Content $_.FullName -TotalCount 1)"
}
"Souhrn: PASS=$pass FAIL=$fail"
if ($fail -gt 0) { exit 1 } else { exit 0 }
