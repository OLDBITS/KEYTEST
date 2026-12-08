foreach id [after info] { catch {after cancel $id} }
proc w {t} { after time $t [info coroutine]; yield }
proc go {} {
    set out "C:/FTP/MSX2_SDCC/PROJETOS/KEYTEST/out"
    catch {diskmanipulator mkdir hda1 /KEYTEST}
    diskmanipulator chdir hda1 /KEYTEST
    catch {diskmanipulator delete hda1 KEYTEST.COM}
    diskmanipulator import hda1 C:/FTP/MSX2_SDCC/PROJETOS/KEYTEST/build/KEYTEST.COM
    reset; w 30
    type_via_keybuf "cd \\keytest\rkeytest\r"; w 8
    set f [open "$out/idle.txt" w]; puts $f [get_screen]; close $f
    catch { puts "joyporta: [plug joyporta]" }
    set f [open "$out/plug.txt" w]; puts $f [join [list [plug joyporta] [plug joyportb] [info commands *joy*]] "\n"]; close $f
    set d [open "$out/t1.done" w]; puts $d ok; close $d
    exit
}
coroutine goco go
