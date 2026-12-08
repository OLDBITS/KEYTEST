foreach id [after info] { catch {after cancel $id} }
proc w {t} { after time $t [info coroutine]; yield }
proc snap {name} { set out "C:/FTP/MSX2_SDCC/PROJETOS/KEYTEST/out"; set f [open "$out/$name.txt" w]; puts $f [get_screen]; close $f }
proc go {} {
    set out "C:/FTP/MSX2_SDCC/PROJETOS/KEYTEST/out"
    catch {diskmanipulator mkdir hda1 /KEYTEST}
    diskmanipulator chdir hda1 /KEYTEST
    catch {diskmanipulator delete hda1 KEYTEST.COM}
    diskmanipulator import hda1 C:/FTP/MSX2_SDCC/PROJETOS/KEYTEST/build/KEYTEST.COM
    reset; w 30
    catch {plug joyporta msxjoystick1}; set pf [open "C:/FTP/MSX2_SDCC/PROJETOS/KEYTEST/out/plug3.txt" w]; puts $pf "[plug joyporta] / [catch {msxjoystick1_config} e] $e"; close $pf
    type_via_keybuf "cd \\keytest\rkeytest\r"; w 6
    set f [open "$out/ready.flag" w]; puts $f ok; close $f
    w 2;   snap k_press1
    w 3;   snap k_press2
    w 3;   snap k_press3
    w 3;   snap k_end
    set d [open "$out/t3.done" w]; puts $d ok; close $d
    exit
}
coroutine goco go

