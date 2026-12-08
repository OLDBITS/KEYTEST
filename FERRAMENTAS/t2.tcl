foreach id [after info] { catch {after cancel $id} }
proc go {} {
    set out "C:/FTP/MSX2_SDCC/PROJETOS/KEYTEST/out"
    set r {}
    lappend r "pl: [catch {machine_info pluggable} e] $e"; lappend r "pld: [catch {machine_info pluggable keyjoystick1} e] $e"; lappend r "events: [info commands *event*]"
    lappend r "plug: [catch {plug joyporta keyjoystick1} e] $e"
    lappend r "kj: [catch {keyjoystick1 configure} e] $e"
    lappend r "pluggables: [catch {plug} e] $e"
    lappend r "ev: [catch {help event} e] $e"
    set f [open "$out/exp.txt" w]; puts $f [join $r "\n"]; close $f
    set d [open "$out/t2.done" w]; puts $d ok; close $d
    exit
}
coroutine goco go

