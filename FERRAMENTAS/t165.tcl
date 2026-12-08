foreach id [after info] { catch {after cancel $id} }
proc w {t} { after time $t [info coroutine]; yield }
set ::cur 0
set ::log {}
proc go {} {
    set out "C:/FTP/MSX2_SDCC/PROJETOS/KEYTEST/out"
    catch {diskmanipulator mkdir hda1 /KEYTEST}
    diskmanipulator chdir hda1 /KEYTEST
    catch {diskmanipulator delete hda1 KEYTEST165.COM}
    diskmanipulator import hda1 C:/FTP/MSX2_SDCC/PROJETOS/KEYTEST/build/KEYTEST165.COM
    reset; w 30
    type_via_keybuf "cd \\keytest\rkeytest165\r"; w 8
    set f [open "$out/k165_idle.txt" w]; puts $f [get_screen]; close $f
    set w0 [debug set_watchpoint write_io 0xA0 {} {set ::cur $::wp_last_value}]
    set w1 [debug set_watchpoint write_io 0xA1 {} {if {$::cur == 15} {lappend ::log $::wp_last_value}}]
    w 0.3
    debug remove_watchpoint $w0
    debug remove_watchpoint $w1
    set f [open "$out/k165_log.txt" w]; puts $f [llength $::log]; puts $f $::log; close $f
    set d [open "$out/t165.done" w]; puts $d ok; close $d
    exit
}
coroutine goco go
