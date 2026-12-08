# build.ps1 - K165SIM.COM (SDCC 4.6.4, MSX-DOS). Uso: powershell -File build.ps1
$ErrorActionPreference='Continue'
$proj = Split-Path $PSScriptRoot -Parent
$b='C:\SDCC\bin'; $env:Path = "$b;$env:Path"
$out = Join-Path $proj 'build'; New-Item -ItemType Directory -Force $out | Out-Null
$src = Join-Path $proj 'src'
Push-Location $out
try {
  & $b\sdasz80 -o crt0.rel "$src\crt0.s"; if ($LASTEXITCODE) { throw 'sdasz80' }
  & $b\sdcc -mz80 -DSIM --no-std-crt0 --code-loc 0x0140 --data-loc 0 "$src\keytest165.c" crt0.rel -o k165sim.ihx 2>&1; if ($LASTEXITCODE) { throw 'sdcc' }
  & $b\sdobjcopy -I ihex -O binary --gap-fill 0 k165sim.ihx K165SIM.COM; if ($LASTEXITCODE) { throw 'objcopy' }
  "K165SIM.COM = $((Get-Item K165SIM.COM).Length) bytes"
} finally { Pop-Location }



