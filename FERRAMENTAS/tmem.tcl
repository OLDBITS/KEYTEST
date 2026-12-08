foreach id [after info] { catch {after cancel $id} }
proc w {t} { after time $t [info coroutine]; yield }
proc go {} {
    set out "C:/FTP/MSX2_SDCC/PROJETOS/KEYTEST/out"
    set r {}
    foreach v {1 31 127 128 129 255} {
        debug write memory 0xBE5 $v
        lappend r "escrevi $v -> li [debug read memory 0xBE5]"
    }
    debug write memory 0xBE5 0x81; lappend r "0x81 -> [debug read memory 0xBE5]"
    debug write memory 0xBE6 0x80; lappend r "0x80 alto -> [debug read memory 0xBE6]"
    set f [open "$out/memtest.txt" w]; puts $f [join $r "\n"]; close $f
    set d [open "$out/tmem.done" w]; puts $d ok; close $d
    exit
}
coroutine goco go
