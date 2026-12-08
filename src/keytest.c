/* KEYTEST - 16-key pad tester for MSXSAMP4 (MM74C922 + 74HC06 board). SDCC, MSX-DOS .COM.
   The board only sends: joystick pins 1-4 = key code (inverted by the 74HC06), pin 6 = key valid (low).
   Reads PSG R#14 (ports A0h/A1h/A2h). Port select = PSG R#15 bit 6 (0 = port 1). Read-only on the pins. */
typedef unsigned char u8;
typedef unsigned short u16;

__sfr __at (0xA0) PSG_A;
__sfr __at (0xA1) PSG_W;
__sfr __at (0xA2) PSG_R;

static void putch(u8 c) __naked
{
    __asm
    ld e, a
    ld c, #2
    jp 5
    __endasm;
}

static u8 getkey(void) __naked      /* BDOS 06h direct console: 0 = no key */
{
    __asm
    ld e, #0xFF
    ld c, #6
    call 5
    ret
    __endasm;
}

static u8 rd_psg(u8 r)
{
    u8 v;
    __asm di __endasm;
    PSG_A = r; v = PSG_R;
    __asm ei __endasm;
    return v;
}

static void wr_psg(u8 r, u8 v)
{
    __asm di __endasm;
    PSG_A = r; PSG_W = v;
    __asm ei __endasm;
}

static void at(u8 row, u8 col) { putch(27); putch('Y'); putch((u8)(32 + row)); putch((u8)(32 + col)); }
static void puts_(const char *s) { while (*s) putch((u8)*s++); }
static void dec2(u8 n) { putch((u8)('0' + n / 10)); putch((u8)('0' + n % 10)); }
static void bits8(u8 v) { u8 i; for (i = 0; i < 8; i++) { putch((u8)((v & 0x80) ? '1' : '0')); v <<= 1; } }

static u8 hits[16];
static u8 r15_orig, r15_now, port;

static void setport(u8 p)
{
    port = p;
    r15_now = (u8)(p == 1 ? (r15_orig & 0xBF) : (r15_orig | 0x40));
    wr_psg(15, r15_now);
}

static void draw_static(void)
{
    putch(27); putch('E');
    putch(27); putch('x'); putch('5');          /* cursor off */
    at(0, 0);  puts_("KEYTEST - 16-key pad tester");
    at(2, 0);  puts_("Joystick port:");
    at(3, 0);  puts_("PSG R14 (b7..b0):");
    at(4, 0);  puts_("Pin6 valid (0=yes):");
    at(5, 0);  puts_("Code (pins1-4 inv):");
    at(6, 0);  puts_("Key / row / column:");
    at(21, 0); puts_("1/2 port  C clear  ESC quit");
}

static void draw_grid(u8 cur)
{
    u8 r, c, k;
    for (r = 0; r < 4; r++) {
        at((u8)(9 + r * 2), 0);
        for (c = 0; c < 4; c++) {
            k = (u8)(r * 4 + c);
            putch(k == cur ? '[' : ' ');
            dec2((u8)(k + 1));
            putch(':');
            if (hits[k] > 99) { putch('+'); putch('+'); } else dec2(hits[k]);
            putch(k == cur ? ']' : ' ');
        }
    }
}

void main(void)
{
    u8 raw, valid, code, last_valid = 0, cur, k, seen, quit = 0, redraw = 1, lraw = 0, lport = 0;
    r15_orig = rd_psg(15);
    setport(1);
    draw_static();
    while (!quit) {
        k = getkey();
        if (k == 27 || k == 'q' || k == 'Q') quit = 1;
        else if (k == '1') { setport(1); redraw = 1; }
        else if (k == '2') { setport(2); redraw = 1; }
        else if (k == 'c' || k == 'C') { for (code = 0; code < 16; code++) hits[code] = 0; redraw = 1; }
        raw = rd_psg(14);
        valid = (u8)((raw & 0x10) == 0);
        code = (u8)((~raw) & 0x0F);
        cur = valid ? code : 0xFF;
        if (valid && !last_valid && hits[code] < 255) { hits[code]++; redraw = 1; }
        last_valid = valid;
        if (raw != lraw || port != lport || redraw) {
            lraw = raw; lport = port;
            at(2, 20);  putch((u8)('0' + port));
            at(3, 20);  bits8(raw);
            at(4, 20);  puts_(valid ? "0 VALID  " : "1 no key ");
            at(5, 20);  if (valid) { putch((u8)(code < 10 ? '0' + code : 'A' + code - 10)); puts_(" (hex)   "); } else puts_("--       ");
            at(6, 20);
            if (valid) { dec2((u8)(code + 1)); puts_("  Y"); putch((u8)('1' + (code >> 2))); puts_(" X"); putch((u8)('1' + (code & 3))); puts_("  "); }
            else puts_("--          ");
            draw_grid(cur);
            seen = 0; for (k = 0; k < 16; k++) if (hits[k]) seen++;
            at(18, 0); puts_("Keys seen: "); dec2(seen); puts_("/16  ");
            redraw = 0;
        }
    }
    wr_psg(15, r15_orig);
    putch(27); putch('y'); putch('5');         /* cursor on */
    putch(27); putch('E');
}

