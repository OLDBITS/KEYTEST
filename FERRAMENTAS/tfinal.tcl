foreach id [after info] { catch {after cancel $id} }
proc w {t} { after time $t [info coroutine]; yield }
proc snap {name} { set out "C:/FTP/MSX2_SDCC/PROJETOS/KEYTEST/out"; set f [open "$out/$name.txt" w]; puts $f [get_screen]; close $f }
proc press {row m} { keymatrixdown $row $m; w 0.3; keymatrixup $row $m; w 0.3 }
proc go {} {
    set out "C:/FTP/MSX2_SDCC/PROJETOS/KEYTEST/out"
    diskmanipulator chdir hda1 /KEYTEST
    catch {diskmanipulator delete hda1 KEYTEST165.COM}
    diskmanipulator import hda1 C:/FTP/MSX2_SDCC/PROJETOS/KEYTEST/build/KEYTEST165.COM
    set throttle off
    reset; w 30
    type_via_keybuf "cd \\keytest\rkeytest165\r"; w 8
    snap f_idle
    press 3 0x08          ;# tecla 2 (porta 2)
    w 1; snap f_port2
    press 7 0x04          ;# ESC
    w 2; snap f_exit
    set d [open "$out/tfinal.done" w]; puts $d ok; close $d
    exit
}
coroutine goco go
