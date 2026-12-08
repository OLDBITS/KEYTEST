foreach id [after info] { catch {after cancel $id} }
proc w {t} { after time $t [info coroutine]; yield }
proc snap {name} { set out "C:/FTP/MSX2_SDCC/PROJETOS/KEYTEST/out"; set f [open "$out/$name.txt" w]; puts $f [get_screen]; close $f }
proc mask {v} { debug write memory 0x9000 [expr {$v & 255}]; debug write memory 0x9001 [expr {($v >> 8) & 255}] }
proc press {row m} { keymatrixdown $row $m; w 0.3; keymatrixup $row $m; w 0.3 }
proc go {} {
    set out "C:/FTP/MSX2_SDCC/PROJETOS/KEYTEST/out"
    catch {diskmanipulator mkdir hda1 /KEYTEST}
    diskmanipulator chdir hda1 /KEYTEST
    catch {diskmanipulator delete hda1 K165SIM.COM}
    diskmanipulator import hda1 C:/FTP/MSX2_SDCC/PROJETOS/KEYTEST/build/K165SIM.COM
    set throttle off
    reset; w 30
    type_via_keybuf "cd \\keytest\rk165sim\r"; w 8
    mask 0; w 0.5
    press 1 0x02          ;# tecla C: zera as contagens
    snap s_idle
    mask 0x0001; w 0.5; snap s_k1
    mask 0x8081; w 0.5; snap s_k3
    mask 0x001F; w 0.5; snap s_five
    mask 0; w 0.5; snap s_rel
    press 4 0x40          ;# tecla K: calibracao
    w 0.5; snap s_cal0
    for {set n 1} {$n <= 16} {incr n} {
        set k [expr {(($n * 5) % 16) + 1}]       ;# fiacao trocada de proposito: pad N esta ligado na tecla K(N)
        mask [expr {1 << ($k - 1)}]; w 0.6
        mask 0; w 0.6
    }
    w 2; snap s_cal
    press 0 0x08          ;# qualquer tecla: volta
    w 0.5
    mask [expr {1 << 5}]; w 0.5; snap s_after
    mask 0
    press 7 0x04          ;# ESC sai
    w 1; snap s_exit
    set d [open "$out/t165sim.done" w]; puts $d ok; close $d
    exit
}
coroutine goco go

