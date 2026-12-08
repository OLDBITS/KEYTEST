/* KEYTEST165 - 16-pad reader tester for the MSXSAMP4 pad board (2x 74HC165 + 74HC06). SDCC, MSX-DOS .COM.
   Board protocol (joystick port, pin n = DB9 pin n):
     pin 6 = LOAD (PSG R#15 b0, port 2: b2)   pin 8 = CLK (PSG R#15 b4, port 2: b5)   pin 1 = DATA (PSG R#14 b0)
   Scan: LOAD low, LOAD high, read bit, then 15 x (CLK high, CLK low, read bit). Pressed key = 1.
   The first bit read is the H input of U1 (K8); bit order below comes from the board netlist.
   R#15 b6 selects the port read in R#14 (0 = port 1); b7 (kana lamp) and unused bits are preserved. */
typedef unsigned char u8;
typedef unsigned short u16;

__sfr __at (0xA0) PSG_A;
__sfr __at (0xA1) PSG_W;
__sfr __at (0xA2) PSG_R;
#ifdef SIM
/* teste sem hardware: simula 2x 74HC165 + 74HC06 + MSX; simmask = pads K1..K16 apertados (bit n-1), escrito pelo script do openMSX */
#define simmask (*(volatile u16 *)0x9000)   /* pagina 2: sempre RAM (a pagina 0 vira ROM durante chamadas do BIOS e a escrita do script se perde) */
static u8 sim_reg, sim_r15, sim_prevck, sim_stage[16];
static const u8 sim_kmap[16] = {8,6,4,2,1,3,5,7,16,14,12,10,9,11,13,15}; /* U1 H..A, U2 H..A (netlist) */
static void sim_write(u8 v)
{
    u8 i, ld, ck;
    if (sim_reg != 15) return;
    sim_r15 = v;
    ld = (u8)((v & 0x40) ? (v & 0x04) : (v & 0x01));
    ck = (u8)((v & 0x40) ? (v & 0x20) : (v & 0x10));
    if (!ld) { for (i = 0; i < 16; i++) sim_stage[i] = (u8)(((simmask >> (sim_kmap[i] - 1)) & 1) ? 0 : 1); }  /* tecla = GND = nivel 0 */
    else if (ck && !sim_prevck) { for (i = 0; i < 15; i++) sim_stage[i] = sim_stage[i + 1]; sim_stage[15] = 1; }
    sim_prevck = ck;
}
static u8 sim_read(void) { if (sim_reg == 15) return sim_r15; return (u8)(0xBE | (sim_stage[0] ? 0 : 1)); }  /* 74HC06 inverte: apertado = 1 */
#define PSG_SEL(r) (sim_reg = (r))
#define PSG_WR(v)  sim_write((u8)(v))
#define PSG_RD()   sim_read()
#else
#define PSG_SEL(r) (PSG_A = (r))
#define PSG_WR(v)  (PSG_W = (v))
#define PSG_RD()   (PSG_R)
#endif
static void putch(u8 c) __naked { __asm
    ld e, a
    ld c, #2
    jp 5
    __endasm; }

static u8 getkey(void) __naked { __asm
    ld e, #0xFF
    ld c, #6
    call 5
    ret
    __endasm; }

__sfr __at (0xA9) PPI_B;
__sfr __at (0xAA) PPI_C;

/* keyboard read straight from the matrix (PPI A9h/AAh), because BDOS console calls are too slow: a scan stalled
   ~0.4 s per BDOS call in the openMSX test and fast pad presses would be missed. Matrix positions: MSX2 Technical
   Handbook fig. 5.17 (international): ESC r7 b2, '1' r0 b3, '2' r3 b3, K r4 b6, C r1 b1, Q r1 b3. 0 = pressed. */
static u8 matrow(u8 row)
{
    u8 v;
    __asm di __endasm;
    PPI_C = (u8)((PPI_C & 0xF0) | row);
    v = PPI_B;
    __asm ei __endasm;
    return v;
}
static u8 pkeys;
static u8 poll_key(void)        /* returns a key code once per press: 27 = ESC, '1', '2', 'K', 'C', 'Q'; 0 = none */
{
    u8 cur = 0, nw;
    if (!(matrow(7) & 0x04)) cur |= 0x01;
    if (!(matrow(0) & 0x08)) cur |= 0x02;
    if (!(matrow(3) & 0x08)) cur |= 0x04;
    if (!(matrow(4) & 0x40)) cur |= 0x08;
    if (!(matrow(1) & 0x02)) cur |= 0x10;
    if (!(matrow(1) & 0x08)) cur |= 0x20;
    nw = (u8)(cur & ~pkeys); pkeys = cur;
    if (nw & 0x01) return 27;
    if (nw & 0x02) return '1';
    if (nw & 0x04) return '2';
    if (nw & 0x08) return 'K';
    if (nw & 0x10) return 'C';
    if (nw & 0x20) return 'Q';
    return 0;
}

static u8 rd_psg(u8 r) { u8 v; __asm di __endasm; PSG_SEL(r); v = PSG_RD(); __asm ei __endasm; return v; }
static void wr_psg(u8 r, u8 v) { __asm di __endasm; PSG_SEL(r); PSG_WR(v); __asm ei __endasm; }

static void at(u8 row, u8 col) { putch(27); putch('Y'); putch((u8)(32 + row)); putch((u8)(32 + col)); }
static void puts_(const char *s) { while (*s) putch((u8)*s++); }
static void dec2(u8 n) { putch((u8)('0' + n / 10)); putch((u8)('0' + n % 10)); }

/* bit read order -> key K number (1..16): from the board netlist (U1: H,G,F,E,D,C,B,A, then U2) */
static const u8 order_default[16] = {8, 6, 4, 2, 1, 3, 5, 7, 16, 14, 12, 10, 9, 11, 13, 15};
static u8 cshow[16];            /* last drawn state of each grid cell */
static u8 keyof[16];            /* bit index -> pad number (1..16), editable by calibration */
static u8 hits[16];             /* per pad (index = pad-1) */
static u8 r15_orig, base, ld, ck, port;

static void setport(u8 p)
{
    port = p;
    ld = (u8)(p == 1 ? 0x01 : 0x04);
    ck = (u8)(p == 1 ? 0x10 : 0x20);
    base = (u8)(p == 1 ? (r15_orig & 0xBF) : (r15_orig | 0x40));
    base = (u8)((base | ld) & (u8)~ck);          /* LOAD high, CLK low (idle) */
    wr_psg(15, base);
}

/* one scan: returns 16 bits, bit i = i-th bit read (1 = pressed). Interrupts off for the whole scan. */
static u16 scan(void)
{
    u16 v = 0, m = 1;
    u8 i, lo = (u8)(base & (u8)~ld), hi = (u8)(base | ck);
    __asm di __endasm;
    PSG_SEL(15); PSG_WR(lo); PSG_WR(base);        /* LOAD pulse */
    for (i = 0; i < 16; i++) {
        PSG_SEL(14);
        if (PSG_RD() & 1) v |= m;
        m <<= 1;
        PSG_SEL(15); PSG_WR(hi); PSG_WR(base);    /* CLK pulse */
    }
    __asm ei __endasm;
    return v;
}

static u8 popcount(u16 v) { u8 n = 0; while (v) { n += (u8)(v & 1); v >>= 1; } return n; }

static void draw_static(void)
{
    putch(27); putch('E'); putch(27); putch('x'); putch('5');
    at(0, 0); puts_("KEYTEST165 - 16-pad reader");
    at(2, 0); puts_("Port:");
    at(3, 0); puts_("Bits (read order, 1=down):");
    at(6, 0); puts_("Held:");
    at(21, 0); puts_("1/2 port K calib C clr ESC");
}

static void draw_live(u16 raw, u8 maxheld, u8 redraw_all)
{
    u8 i, r, c, k, n = 0;
    at(2, 6); putch((u8)('0' + port));
    at(4, 0); for (i = 0; i < 16; i++) putch((u8)((raw >> i) & 1 ? '1' : '0'));
    at(6, 6); n = popcount(raw); dec2(n); puts_("  max "); dec2(maxheld); puts_("  ");
    at(7, 0); for (i = 0; i < 16; i++) if ((raw >> i) & 1) { dec2(keyof[i]); putch(' '); } else { puts_("   "); }
    for (r = 0; r < 4; r++) {
        for (c = 0; c < 4; c++) {
            u8 pad = (u8)(r * 4 + c + 1), down = 0, code;
            for (i = 0; i < 16; i++) if (keyof[i] == pad && ((raw >> i) & 1)) down = 1;
            k = (u8)(pad - 1);
            code = (u8)((down ? 0x80 : 0) | (hits[k] > 99 ? 100 : hits[k]));
            if (code == cshow[k] && !redraw_all) continue;       /* only redraw the cells that changed (console output is slow) */
            cshow[k] = code;
            at((u8)(9 + r * 2), (u8)(c * 7));
            putch(down ? '[' : ' '); dec2(pad); putch(':');
            if (hits[k] > 99) { putch('+'); putch('+'); } else dec2(hits[k]);
            putch(down ? ']' : ' ');
        }
    }    at(18, 0);
    if (raw == 0xFFFF) puts_("ALL 16 HIGH: no board/stuck?");
    else if (n > 4) puts_("more than 4 down (sw limit 4)");
    else puts_("                             ");
}

static void calibrate(void)
{
    u8 table[16], used[16], pad, i, k, stable, done = 0, cancel = 0, nd = 0;
    u16 raw;
    for (i = 0; i < 16; i++) { used[i] = 0; table[i] = 0; }
    putch(27); putch('E');
    at(0, 0); puts_("CALIBRATION");
    at(1, 0); puts_("Press ONE pad at a time,");
    at(2, 0); puts_("in the order shown. ESC=quit");
    for (pad = 1; pad <= 16 && !cancel; pad++) {
        at(4, 0); puts_("Press pad "); dec2(pad); puts_(" of 16     ");
        stable = 0; done = 0;
        while (!done && !cancel) {
            k = poll_key();
            if (k == 27) { cancel = 1; break; }
            raw = scan();
            nd = popcount(raw);
            if (nd == 1) {
                for (i = 0; i < 16; i++) if ((raw >> i) & 1) break;
                if (stable < 255) stable++;
                if (stable >= 8) {
                    if (used[i]) { at(6, 0); puts_("bit already used - retry  "); }
                    else { used[i] = 1; table[i] = pad; at(6, 0); puts_("ok (bit "); dec2(i); puts_(")          "); done = 1; }
                }
            } else stable = 0;
        }
        if (done) {                       /* wait release */
            stable = 0;
            while (stable < 8 && !cancel) { if (poll_key() == 27) cancel = 1; if (scan() == 0) stable++; else stable = 0; }
        }
    }
    if (!cancel) {
        for (i = 0; i < 16; i++) keyof[i] = table[i];
        for (i = 0; i < 16; i++) hits[i] = 0;
        putch(27); putch('E');
        at(0, 0); puts_("Calibration done. Table:");
        at(2, 0); puts_("bit>pad");
        for (i = 0; i < 16; i++) { at((u8)(3 + (i >> 2)), (u8)((i & 3) * 7)); dec2(i); putch('>'); dec2(keyof[i]); }
        at(9, 0); puts_("Write this table down; it");
        at(10, 0); puts_("replaces the default order");
        at(11, 0); puts_("until you quit. Press a key");
        while (!poll_key()) { }
    }
    draw_static();
}

void main(void)
{
    u8 i, k, quit = 0, maxheld = 0, nd, force = 1;
    u16 raw, prev = 0, lraw = 0xAAAA;
    for (i = 0; i < 16; i++) { keyof[i] = order_default[i]; hits[i] = 0; }
    r15_orig = rd_psg(15);
    setport(1);
    draw_static();
    while (!quit) {
        k = poll_key();
        if (k == 27 || k == 'Q') quit = 1;
        else if (k == '1') { setport(1); lraw = 0xAAAA; force = 1; }
        else if (k == '2') { setport(2); lraw = 0xAAAA; force = 1; }
        else if (k == 'C') { for (i = 0; i < 16; i++) hits[i] = 0; maxheld = 0; lraw = 0xAAAA; force = 1; }
        else if (k == 'K') { calibrate(); lraw = 0xAAAA; force = 1; }
        raw = scan();
        nd = popcount(raw);
        if (raw != 0xFFFF) {
            for (i = 0; i < 16; i++) if (((raw >> i) & 1) && !((prev >> i) & 1) && hits[keyof[i] - 1] < 255) hits[keyof[i] - 1]++;
            if (nd > maxheld) maxheld = nd;
        }
        prev = raw;
        if (raw != lraw) { lraw = raw; draw_live(raw, maxheld, force); force = 0; }
    }
    wr_psg(15, r15_orig);
    putch(27); putch('y'); putch('5'); putch(27); putch('E');
    while (getkey()) { }                          /* drop the keys the BIOS buffered while we polled the matrix */
}
