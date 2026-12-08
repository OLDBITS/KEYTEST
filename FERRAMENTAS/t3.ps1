Add-Type @"
using System; using System.Runtime.InteropServices;
public class K { [DllImport("user32.dll")] public static extern void keybd_event(byte vk, byte sc, uint fl, UIntPtr ex);
 [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h); }
"@
$out='C:\FTP\MSX2_SDCC\PROJETOS\KEYTEST\out'
Remove-Item "$out\ready.flag","$out\t3.done","$out\k_*.txt" -ea 0
$op = Start-Process 'C:\Program Files\openMSX\openmsx.exe' -ArgumentList '-machine','CIEL_Expert-Turbo','-ext','ram1mb','-ext','moonsound','-ext','SunriseIDE_Nextor','-hda','C:\FTP\hd4gmsx.dsk','-script','C:/FTP/MSX2_SDCC/PROJETOS/KEYTEST/FERRAMENTAS/t3.tcl' -PassThru
$t=0; while(-not (Test-Path "$out\ready.flag") -and $t -lt 120 -and -not $op.HasExited){Start-Sleep -Milliseconds 500;$t++}
Start-Sleep -Milliseconds 300
$op.Refresh(); $ws=New-Object -ComObject WScript.Shell; $okA=$ws.AppActivate($op.Id); $okF=[K]::SetForegroundWindow($op.MainWindowHandle); "hwnd=$($op.MainWindowHandle) activate=$okA fg=$okF"; Start-Sleep -Milliseconds 500
$UP=0x26;$LEFT=0x25;$SP=0x20;$sc=@{0x26=0x48;0x25=0x4B;0x20=0x39}
function Press($keys,$ms){ foreach($k in $keys){$e=if($k -eq 0x20){0}else{1}; [K]::keybd_event([byte]$k,[byte]$sc[$k],$e,[UIntPtr]::Zero)}; Start-Sleep -Milliseconds $ms; foreach($k in $keys){$e=if($k -eq 0x20){2}else{3}; [K]::keybd_event([byte]$k,[byte]$sc[$k],$e,[UIntPtr]::Zero)} }
Start-Sleep -Milliseconds 400
Press @($UP,$SP) 1800     # tecla 2  (codigo 1)
Start-Sleep -Milliseconds 900
Press @($LEFT,$SP) 1800   # tecla 5  (codigo 4)
$t=0; while(-not (Test-Path "$out\t3.done") -and $t -lt 60 -and -not $op.HasExited){Start-Sleep -Seconds 1;$t++}
if(-not $op.HasExited){Stop-Process $op -Force}
'fim'


