# build.ps1 - KEYTEST165.COM (SDCC 4.6.4, MSX-DOS). Uso: powershell -File build.ps1
$ErrorActionPreference='Continue'
$proj = Split-Path $PSScriptRoot -Parent
$b='C:\SDCC\bin'; $env:Path = "$b;$env:Path"
$out = Join-Path $proj 'build'; New-Item -ItemType Directory -Force $out | Out-Null
$src = Join-Path $proj 'src'
Push-Location $out
try {
  & $b\sdasz80 -o crt0.rel "$src\crt0.s"; if ($LASTEXITCODE) { throw 'sdasz80' }
  & $b\sdcc -mz80 --no-std-crt0 --code-loc 0x0140 --data-loc 0 "$src\keytest165.c" crt0.rel -o keytest165.ihx 2>&1; if ($LASTEXITCODE) { throw 'sdcc' }
  & $b\sdobjcopy -I ihex -O binary --gap-fill 0 keytest165.ihx KEYTEST165.COM; if ($LASTEXITCODE) { throw 'objcopy' }
  "KEYTEST165.COM = $((Get-Item KEYTEST165.COM).Length) bytes"
} finally { Pop-Location }


