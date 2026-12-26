#include <stdint.h>

// Struttura Multiboot per leggere il Framebuffer Grafico (800x600x32)
typedef struct {
    uint32_t flags;
    uint32_t mem_lower;
    uint32_t mem_upper;
    uint32_t boot_device;
    uint32_t cmdline;
    uint32_t mods_count;
    uint32_t mods_addr;
    uint32_t syms[4];
    uint32_t mmap_length;
    uint32_t mmap_addr;
    uint32_t drives_length;
    uint32_t drives_addr;
    uint32_t config_table;
    uint32_t boot_loader_name;
    uint32_t apm_table;
    uint32_t vbe_control_info;
    uint32_t vbe_mode_info;
    uint16_t vbe_mode;
    uint16_t vbe_interface_seg;
    uint16_t vbe_interface_off;
    uint16_t vbe_interface_len;
    uint64_t framebuffer_addr;
    uint32_t framebuffer_pitch;
    uint32_t framebuffer_width;
    uint32_t framebuffer_height;
    uint8_t framebuffer_bpp;
} __attribute__((packed)) multiboot_info_t;

uint32_t* fb;
uint32_t pitch;
int screen_w = 800;
int screen_h = 600;

// Double Buffer in RAM per animazioni fluide senza sfarfallio
static uint32_t backbuffer[800 * 600];

// Temi Colore
int tema_corrente = 1;
uint32_t col_bg_top = 0x070B1E;
uint32_t col_bg_bot = 0x162447;
uint32_t col_accent = 0x00E5FF;
uint32_t col_win_bg = 0x10182E;
uint32_t col_win_bar = 0x1F4068;
uint32_t col_text   = 0xFFFFFF;

// Stato OS e App
int app_aperta = 0; // 0=Desktop, 1=Space, 2=Matrix, 3=Paint, 4=Calc, 5=Info

// Font Bitmap 8x8 completo (A-Z, 0-9, simboli)
static const uint8_t font8x8[96][8] = {
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00}, // ' '
    {0x18,0x3C,0x3C,0x18,0x18,0x00,0x18,0x00}, // '!'
    {0x36,0x36,0x00,0x00,0x00,0x00,0x00,0x00}, // '"'
    {0x36,0x36,0x7F,0x36,0x7F,0x36,0x36,0x00}, // '#'
    {0x0C,0x3E,0x03,0x1E,0x30,0x1F,0x0C,0x00}, // '$'
    {0x00,0x63,0x33,0x18,0x0C,0x66,0x63,0x00}, // '%'
    {0x1C,0x36,0x1C,0x6E,0x3B,0x33,0x6E,0x00}, // '&'
    {0x06,0x06,0x03,0x00,0x00,0x00,0x00,0x00}, // '''
    {0x18,0x0C,0x06,0x06,0x06,0x0C,0x18,0x00}, // '('
    {0x06,0x0C,0x18,0x18,0x18,0x0C,0x06,0x00}, // ')'
    {0x00,0x66,0x3C,0xFF,0x3C,0x66,0x00,0x00}, // '*'
    {0x00,0x0C,0x0C,0x3F,0x0C,0x0C,0x00,0x00}, // '+'
    {0x00,0x00,0x00,0x00,0x00,0x0C,0x0C,0x06}, // ','
    {0x00,0x00,0x00,0x3F,0x00,0x00,0x00,0x00}, // '-'
    {0x00,0x00,0x00,0x00,0x00,0x0C,0x0C,0x00}, // '.'
    {0x60,0x30,0x18,0x0C,0x06,0x03,0x01,0x00}, // '/'
    {0x3E,0x63,0x73,0x7B,0x6F,0x67,0x3E,0x00}, // '0'
    {0x0C,0x0E,0x0C,0x0C,0x0C,0x0C,0x3F,0x00}, // '1'
    {0x1E,0x33,0x30,0x1C,0x06,0x33,0x3F,0x00}, // '2'
    {0x1E,0x33,0x30,0x1C,0x30,0x33,0x1E,0x00}, // '3'
    {0x38,0x3C,0x36,0x33,0x7F,0x30,0x78,0x00}, // '4'
    {0x3F,0x03,0x1F,0x30,0x30,0x33,0x1E,0x00}, // '5'
    {0x1C,0x06,0x03,0x1F,0x33,0x33,0x1E,0x00}, // '6'
    {0x3F,0x33,0x30,0x18,0x0C,0x0C,0x0C,0x00}, // '7'
    {0x1E,0x33,0x33,0x1E,0x33,0x33,0x1E,0x00}, // '8'
    {0x1E,0x33,0x33,0x3E,0x30,0x18,0x0E,0x00}, // '9'
    {0x00,0x0C,0x0C,0x00,0x00,0x0C,0x0C,0x00}, // ':'
    {0x00,0x0C,0x0C,0x00,0x00,0x0C,0x0C,0x06}, // ';'
    {0x18,0x0C,0x06,0x03,0x06,0x0C,0x18,0x00}, // '<'
    {0x00,0x00,0x3F,0x00,0x00,0x3F,0x00,0x00}, // '='
    {0x06,0x0C,0x18,0x30,0x18,0x0C,0x06,0x00}, // '>'
    {0x1E,0x33,0x30,0x18,0x0C,0x00,0x0C,0x00}, // '?'
    {0x3E,0x63,0x7B,0x7B,0x7B,0x03,0x1E,0x00}, // '@'
    {0x0C,0x1E,0x33,0x33,0x3F,0x33,0x33,0x00}, // 'A'
    {0x3F,0x66,0x66,0x3E,0x66,0x66,0x3F,0x00}, // 'B'
    {0x3C,0x66,0x03,0x03,0x03,0x66,0x3C,0x00}, // 'C'
    {0x1F,0x36,0x66,0x66,0x66,0x36,0x1F,0x00}, // 'D'
    {0x7F,0x46,0x16,0x1E,0x16,0x46,0x7F,0x00}, // 'E'
    {0x7F,0x46,0x16,0x1E,0x16,0x06,0x0F,0x00}, // 'F'
    {0x3C,0x66,0x03,0x03,0x73,0x66,0x7C,0x00}, // 'G'
    {0x33,0x33,0x33,0x3F,0x33,0x33,0x33,0x00}, // 'H'
    {0x1E,0x0C,0x0C,0x0C,0x0C,0x0C,0x1E,0x00}, // 'I'
    {0x78,0x30,0x30,0x30,0x33,0x33,0x1E,0x00}, // 'J'
    {0x67,0x66,0x36,0x1E,0x36,0x66,0x67,0x00}, // 'K'
    {0x0F,0x06,0x06,0x06,0x46,0x66,0x7F,0x00}, // 'L'
    {0x63,0x77,0x7F,0x7F,0x6B,0x63,0x63,0x00}, // 'M'
    {0x63,0x67,0x6F,0x7B,0x73,0x63,0x63,0x00}, // 'N'
    {0x1C,0x36,0x63,0x63,0x63,0x36,0x1C,0x00}, // 'O'
    {0x3F,0x66,0x66,0x3E,0x06,0x06,0x0F,0x00}, // 'P'
    {0x1E,0x33,0x33,0x33,0x3B,0x1E,0x38,0x00}, // 'Q'
    {0x3F,0x66,0x66,0x3E,0x36,0x66,0x67,0x00}, // 'R'
    {0x1E,0x33,0x07,0x0E,0x38,0x33,0x1E,0x00}, // 'S'
    {0x3F,0x2D,0x0C,0x0C,0x0C,0x0C,0x1E,0x00}, // 'T'
    {0x33,0x33,0x33,0x33,0x33,0x33,0x3F,0x00}, // 'U'
    {0x33,0x33,0x33,0x33,0x33,0x1E,0x0C,0x00}, // 'V'
    {0x63,0x63,0x63,0x6B,0x7F,0x77,0x63,0x00}, // 'W'
    {0x63,0x63,0x36,0x1C,0x1C,0x36,0x63,0x00}, // 'X'
    {0x33,0x33,0x33,0x1E,0x0C,0x0C,0x1E,0x00}, // 'Y'
    {0x7F,0x63,0x31,0x18,0x4C,0x66,0x7F,0x00}, // 'Z'
    {0x1E,0x06,0x06,0x06,0x06,0x06,0x1E,0x00}, // '['
    {0x03,0x06,0x0C,0x18,0x30,0x60,0x40,0x00}, // '\'
    {0x1E,0x18,0x18,0x18,0x18,0x18,0x1E,0x00}, // ']'
    {0x08,0x1C,0x36,0x63,0x00,0x00,0x00,0x00}, // '^'
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xFF}, // '_'
    {0x0C,0x0C,0x18,0x00,0x00,0x00,0x00,0x00}, // '`'
    {0x00,0x00,0x1E,0x30,0x3E,0x33,0x6E,0x00}, // 'a'
    {0x07,0x06,0x06,0x3E,0x66,0x66,0x3B,0x00}, // 'b'
    {0x00,0x00,0x1E,0x33,0x03,0x33,0x1E,0x00}, // 'c'
    {0x38,0x30,0x30,0x3E,0x33,0x33,0x6E,0x00}, // 'd'
    {0x00,0x00,0x1E,0x33,0x3F,0x03,0x1E,0x00}, // 'e'
    {0x1C,0x36,0x06,0x0F,0x06,0x06,0x0F,0x00}, // 'f'
    {0x00,0x00,0x6E,0x33,0x33,0x3E,0x30,0x1F}, // 'g'
    {0x07,0x06,0x36,0x6E,0x66,0x66,0x67,0x00}, // 'h'
    {0x0C,0x00,0x0E,0x0C,0x0C,0x0C,0x1E,0x00}, // 'i'
    {0x30,0x00,0x30,0x30,0x30,0x33,0x33,0x1E}, // 'j'
    {0x07,0x06,0x66,0x36,0x1E,0x36,0x67,0x00}, // 'k'
    {0x0E,0x0C,0x0C,0x0C,0x0C,0x0C,0x1E,0x00}, // 'l'
    {0x00,0x00,0x33,0x7F,0x7F,0x6B,0x63,0x00}, // 'm'
    {0x00,0x00,0x1F,0x33,0x33,0x33,0x33,0x00}, // 'n'
    {0x00,0x00,0x1E,0x33,0x33,0x33,0x1E,0x00}, // 'o'
    {0x00,0x00,0x3B,0x66,0x66,0x3E,0x06,0x0F}, // 'p'
    {0x00,0x00,0x6E,0x33,0x33,0x3E,0x30,0x78}, // 'q'
    {0x00,0x00,0x3B,0x6E,0x66,0x06,0x0F,0x00}, // 'r'
    {0x00,0x00,0x3E,0x03,0x1E,0x30,0x1F,0x00}, // 's'
    {0x08,0x0C,0x3E,0x0C,0x0C,0x2C,0x18,0x00}, // 't'
    {0x00,0x00,0x33,0x33,0x33,0x33,0x6E,0x00}, // 'u'
    {0x00,0x00,0x33,0x33,0x33,0x1E,0x0C,0x00}, // 'v'
    {0x00,0x00,0x63,0x6B,0x7F,0x7F,0x36,0x00}, // 'w'
    {0x00,0x00,0x63,0x36,0x1C,0x36,0x63,0x00}, // 'x'
    {0x00,0x00,0x33,0x33,0x33,0x3E,0x30,0x1F}, // 'y'
    {0x00,0x00,0x3F,0x19,0x0C,0x26,0x3F,0x00}, // 'z'
    {0x38,0x0C,0x0C,0x07,0x0C,0x0C,0x38,0x00}, // '{'
    {0x18,0x18,0x18,0x00,0x18,0x18,0x18,0x00}, // '|'
    {0x07,0x0C,0x0C,0x38,0x0C,0x0C,0x07,0x00}, // '}'
    {0x6E,0x3B,0x00,0x00,0x00,0x00,0x00,0x00}, // '~'
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00}
};

// I/O Hardware Porte x86 (Tastiera, Orologio CMOS, Speaker)
static inline uint8_t inb(uint16_t port) {
    uint8_t ret;
    asm volatile ("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

static inline void outb(uint16_t port, uint8_t val) {
    asm volatile ("outb %0, %1" : : "a"(val), "Nd"(port));
}

void delay_cycles(volatile uint32_t count) {
    while (count--) asm volatile("nop");
}

// Funzioni Grafiche Base su Backbuffer
void put_pixel(int x, int y, uint32_t color) {
    if (x >= 0 && x < 800 && y >= 0 && y < 600) {
        backbuffer[y * 800 + x] = color;
    }
}

void fill_rect(int x, int y, int w, int h, uint32_t color) {
    for (int j = y; j < y + h; j++) {
        if (j < 0 || j >= 600) continue;
        for (int i = x; i < x + w; i++) {
            if (i >= 0 && i < 800) backbuffer[j * 800 + i] = color;
        }
    }
}

void draw_circle(int cx, int cy, int r, uint32_t color) {
    for (int y = -r; y <= r; y++) {
        for (int x = -r; x <= r; x++) {
            if (x * x + y * y <= r * r) put_pixel(cx + x, cy + y, color);
        }
    }
}

// Sfumatura verticale morbida
uint32_t lerp_color(uint32_t c1, uint32_t c2, int t, int max_t) {
    int r1 = (c1 >> 16) & 0xFF, g1 = (c1 >> 8) & 0xFF, b1 = c1 & 0xFF;
    int r2 = (c2 >> 16) & 0xFF, g2 = (c2 >> 8) & 0xFF, b2 = c2 & 0xFF;
    int r = r1 + (r2 - r1) * t / max_t;
    int g = g1 + (g2 - g1) * t / max_t;
    int b = b1 + (b2 - b1) * t / max_t;
    return (r << 16) | (g << 8) | b;
}

void draw_char_scaled(int x, int y, char c, uint32_t color, int scale) {
    if (c < 32 || c > 127) c = '?';
    const uint8_t* glyph = font8x8[c - 32];
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            if (glyph[row] & (1 << col)) {
                fill_rect(x + col * scale, y + row * scale, scale, scale, color);
            }
        }
    }
}

void draw_text(int x, int y, const char* str, uint32_t color, int scale) {
    int cx = x;
    while (*str) {
        draw_char_scaled(cx, y, *str, color, scale);
        cx += 8 * scale;
        str++;
    }
}

void draw_int(int x, int y, int val, uint32_t color, int scale) {
    char buf[16];
    int i = 0;
    if (val == 0) { buf[i++] = '0'; }
    else {
        if (val < 0) { draw_char_scaled(x, y, '-', color, scale); x += 8 * scale; val = -val; }
        char tmp[16];
        int k = 0;
        while (val > 0) { tmp[k++] = '0' + (val % 10); val /= 10; }
        while (k > 0) buf[i++] = tmp[--k];
    }
    buf[i] = 0;
    draw_text(x, y, buf, color, scale);
}

// Copia istantanea del Backbuffer sullo schermo reale (Zero sfarfallio!)
void swap_buffers() {
    uint32_t row_stride = pitch / 4;
    for (int y = 0; y < 600; y++) {
        uint32_t* dst = fb + y * row_stride;
        uint32_t* src = backbuffer + y * 800;
        for (int x = 0; x < 800; x++) {
            dst[x] = src[x];
        }
    }
}

// Lettura Orologio Hardware CMOS del PC
uint8_t read_cmos(uint8_t reg) {
    outb(0x70, reg);
    uint8_t val = inb(0x71);
    return (val & 0x0F) + ((val / 16) * 10);
}

// Tastiera PS/2 Scancode
uint8_t poll_key() {
    if (inb(0x64) & 1) {
        uint8_t sc = inb(0x60);
        if (!(sc & 0x80)) return sc; // Solo pressione tasto
    }
    return 0;
}

// Disegna Finestra stile Modern OS con Ombra 3D e Bordo Luminoso
void draw_window(int x, int y, int w, int h, const char* title) {
fill_rect(x + 6, y + 6, w, h, 0x040610); // Ombra morbida
fill_rect(x, y, w, h, col_win_bg);       // Corpo finestra
fill_rect(x, y, w, 30, col_win_bar);     // Barra titolo
fill_rect(x, y, w, 2, col_accent);       // Linea neon superiore
fill_rect(x, y + h - 2, w, 2, col_accent);
fill_rect(x, y, 2, h, col_accent);
fill_rect(x + w - 2, y, 2, h, col_accent);
draw_text(x + 12, y + 8, title, 0xFFFFFF, 2);
// Pulsante [ESC = Chiudi]
fill_rect(x + w - 95, y + 5, 86, 20, 0xD92027);
draw_text(x + w - 88, y + 8, "ESC:ESCI", 0xFFFFFF, 1);
}
void cambia_tema(int t) {
tema_corrente = t;
if (t == 1) { // Notte Spaziale
col_bg_top = 0x070B1E; col_bg_bot = 0x162447; col_accent = 0x00E5FF;
col_win_bg = 0x10182E; col_win_bar = 0x1F4068; col_text = 0xFFFFFF;
} else if (t == 2) { // Cyber Neon
col_bg_top = 0x020D06; col_bg_bot = 0x072B14; col_accent = 0x00FF66;
col_win_bg = 0x061A0E; col_win_bar = 0x0E4022; col_text = 0xCCFFDD;
} else if (t == 3) { // Ghiaccio Chiaro (Alto Contrasto)
col_bg_top = 0xB8D8EB; col_bg_bot = 0xE8F4F8; col_accent = 0x0066CC;
col_win_bg = 0xFFFFFF; col_win_bar = 0x0077DD; col_text = 0x111122;
} else { // Tramonto Fuoco
col_bg_top = 0x1E0818; col_bg_bot = 0x4A1228; col_accent = 0xFF9900;
col_win_bg = 0x260C1E; col_win_bar = 0x6B1839; col_text = 0xFFF0E0;
}
}
void draw_desktop_background() {
for (int y = 0; y < 560; y++) {
uint32_t c = lerp_color(col_bg_top, col_bg_bot, y, 560);
for (int x = 0; x < 800; x++) backbuffer[y * 800 + x] = c;
}
// Stelline sullo sfondo
for (int s = 0; s < 45; s++) {
int sx = (s * 173 + 41) % 790;
int sy = (s * 97 + 23) % 520;
fill_rect(sx, sy, 2, 2, 0xFFFFFF);
}
// Grande Falce di Luna Grafica al centro del Desktop
draw_circle(430, 250, 85, col_accent);
draw_circle(458, 232, 74, lerp_color(col_bg_top, col_bg_bot, 250, 560));
draw_text(335, 355, "LUNA OS PC v1.0", col_accent, 2);
draw_text(315, 380, "Created by Simone (@lunaosofficial)", 0xAABBDD, 1);
// Icone Desktop a sinistra
const char* nomi[6] = {
"[1] SPACE DODGE",
"[2] MATRIX RAIN",
"[3] LUNA PAINT",
"[4] CALCOLATRICE",
"[5] INFO SISTEMA",
"[6] CAMBIA TEMA"
};
uint32_t colori_icone[6] = {0x00E5FF, 0x00FF66, 0xFFCC00, 0xFF5577, 0xAA77FF, 0xFF8800};
for (int i = 0; i < 6; i++) {
int iy = 35 + i * 82;
fill_rect(25, iy, 210, 62, col_win_bg);
fill_rect(25, iy, 8, 62, colori_icone[i]);
fill_rect(42, iy + 14, 34, 34, colori_icone[i]);
draw_text(86, iy + 23, nomi[i], col_text, 1);
}
// Barra delle Applicazioni in basso (Taskbar)
fill_rect(0, 560, 800, 40, 0x080C18);
fill_rect(0, 560, 800, 2, col_accent);
fill_rect(8, 566, 130, 28, col_accent);
draw_text(22, 573, "LUNA START", 0x050814, 1);
draw_text(160, 576, "Premi tasti [1-6] per aprire le App | [ESC] Chiudi Finestra", 0xCCCCCC, 1);
// Orologio Hardware Reale del PC in basso a destra
int hh = read_cmos(0x04);
int mm = read_cmos(0x02);
int ss = read_cmos(0x00);
draw_int(715, 573, hh, 0xFFFFFF, 2);
draw_text(747, 573, ":", col_accent, 2);
if (mm < 10) { draw_text(762, 573, "0", 0xFFFFFF, 2); draw_int(778, 573, mm, 0xFFFFFF, 2); }
else draw_int(762, 573, mm, 0xFFFFFF, 2);
(void)ss;
}
// --- ANIMAZIONE BOOT GRAFICA ---
void boot_animation() {
for (int p = 0; p <= 100; p += 2) {
fill_rect(0, 0, 800, 600, 0x060918);
draw_circle(400, 210, 65, 0x00E5FF);
draw_circle(422, 195, 56, 0x060918);
draw_text(285, 305, "LUNA OS GRAPHIC", 0xFFFFFF, 2);
draw_text(310, 335, "Avvio motore grafico HD...", 0x00E5FF, 1);
// Barra progresso animata
fill_rect(200, 375, 400, 24, 0x162447);
fill_rect(202, 377, p * 396 / 100, 20, 0x00E5FF);
swap_buffers();
delay_cycles(900000);
}
}
// --- APP 1: SPACE DODGE FLUIDO ---
void run_space_dodge() {
int ship_x = 380;
int score = 0;
int met_x[5] = {180, 300, 420, 540, 620};
int met_y[5] = {100, 180, 130, 220, 150};
uint32_t seed = 12345;
while (1) {
uint8_t k = poll_key();
if (k == 0x01) return; // ESC
if (k == 0x4B || k == 0x1E) ship_x -= 22; // Freccia Sx o A
if (k == 0x4D || k == 0x20) ship_x += 22; // Freccia Dx o D
if (ship_x < 140) ship_x = 140;
if (ship_x > 640) ship_x = 640;
draw_desktop_background();
draw_window(120, 60, 560, 460, "LUNA SPACE DODGE (Frecce Sx/Dx)");
fill_rect(130, 95, 540, 415, 0x050814);
// Muovi meteoriti
for (int i = 0; i < 5; i++) {
met_y[i] += 6 + (score / 100);
if (met_y[i] > 490) {
seed = seed * 1103515245 + 12345;
met_x[i] = 150 + ((seed >> 16) % 490);
met_y[i] = 105;
score += 10;
}
draw_circle(met_x[i], met_y[i], 12, 0xFF4422);
draw_circle(met_x[i] - 3, met_y[i] - 3, 5, 0xFFAA00);
// Collisione
if (met_y[i] > 445 && met_x[i] > ship_x - 22 && met_x[i] < ship_x + 22) {
score = 0;
met_y[i] = 105;
}
}
// Disegna Astronave
fill_rect(ship_x - 16, 465, 32, 16, 0x00E5FF);
fill_rect(ship_x - 6, 452, 12, 14, 0xFFFFFF);
fill_rect(ship_x - 12, 481, 8, 8, 0xFF9900);
fill_rect(ship_x + 4, 481, 8, 8, 0xFF9900);
draw_text(145, 105, "PUNTEGGIO:", 0xFFFFFF, 2);
draw_int(320, 105, score, 0x00FF66, 2);
swap_buffers();
delay_cycles(650000);
}
}
// --- APP 2: MATRIX RAIN FLUIDO ---
void run_matrix() {
int col_y[32];
for (int i = 0; i < 32; i++) col_y[i] = 100 + (i * 29) % 350;
uint32_t rnd = 98765;
while (1) {
if (poll_key() == 0x01) return;
draw_desktop_background();
draw_window(120, 60, 560, 460, "LUNA MATRIX STREAM");
fill_rect(130, 95, 540, 415, 0x020A04);
for (int i = 0; i < 32; i++) {
int cx = 140 + i * 16;
for (int tail = 0; tail < 10; tail++) {
int cy = col_y[i] - tail * 16;
if (cy >= 100 && cy <= 490) {
rnd = rnd * 1664525 + 1013904223;
char ch = ((rnd >> 24) & 1) ? '1' : '0';
uint32_t c = (tail == 0) ? 0xFFFFFF : (0x00FF44 - tail * 0x001500);
draw_char_scaled(cx, cy, ch, c, 2);
}
}
col_y[i] += 8;
if (col_y[i] > 620) col_y[i] = 100;
}
swap_buffers();
delay_cycles(600000);
}
}
// --- APP 3: LUNA PAINT ---
void run_paint() {
static uint32_t canvas[520 * 380];
static int init = 0;
if (!init) {
for (int i = 0; i < 520 * 380; i++) canvas[i] = 0x0B1021;
init = 1;
}
int px = 260, py = 190;
uint32_t colors[5] = {0x00E5FF, 0x00FF66, 0xFFCC00, 0xFF3366, 0xFFFFFF};
int c_idx = 0;
while (1) {
uint8_t k = poll_key();
if (k == 0x01) return; // ESC
if (k == 0x48 && py > 6) py -= 6;   // Su
if (k == 0x50 && py < 370) py += 6; // Giu
if (k == 0x4B && px > 6) px -= 6;   // Sx
if (k == 0x4D && px < 510) px += 6; // Dx
if (k == 0x2E) c_idx = (c_idx + 1) % 5; // Tasto C = Cambia colore
if (k == 0x13) { for (int i = 0; i < 520 * 380; i++) canvas[i] = 0x0B1021; } // R = Pulisci
// Disegna pennello continuo
for (int dy = -3; dy <= 3; dy++) {
for (int dx = -3; dx <= 3; dx++) {
canvas[(py + dy) * 520 + (px + dx)] = colors[c_idx];
}
}
draw_desktop_background();
draw_window(120, 50, 560, 480, "LUNA PAINT (Frecce=Disegna C=Colore R=Pulisci)");
for (int y = 0; y < 380; y++) {
for (int x = 0; x < 520; x++) {
put_pixel(140 + x, 95 + y, canvas[y * 520 + x]);
}
}
draw_text(145, 490, "COLORE ATTIVO:", col_text, 2);
fill_rect(380, 488, 60, 22, colors[c_idx]);
swap_buffers();
delay_cycles(300000);
}
}
// --- APP 4: CALCOLATRICE ---
void run_calc() {
int num = 0, acc = 0, op = 0;
while (1) {
uint8_t k = poll_key();
if (k == 0x01) return;
if (k >= 0x02 && k <= 0x0A) num = num * 10 + (k - 1); // 1-9
if (k == 0x0B) num = num * 10; // 0
if (k == 0x0D || k == 0x4E) { acc = num; num = 0; op = 1; } // +
if (k == 0x0C || k == 0x4A) { acc = num; num = 0; op = 2; } // -
if (k == 0x1C) { // INVIO
if (op == 1) num = acc + num;
if (op == 2) num = acc - num;
op = 0;
}
if (k == 0x2E) { num = 0; acc = 0; op = 0; } // C
draw_desktop_background();
draw_window(200, 120, 400, 320, "LUNA CALCOLATRICE");
fill_rect(225, 175, 350, 55, 0x050814);
draw_int(240, 190, num, 0x00FF66, 3);
draw_text(225, 260, "Digita numeri [0-9]", col_text, 2);
draw_text(225, 295, "[+] Somma  [-] Sottrai", col_accent, 2);
draw_text(225, 330, "[INVIO] = Risultato", col_text, 2);
draw_text(225, 365, "[C] Azzera tutto", 0xFF6666, 2);
swap_buffers();
delay_cycles(300000);
}
}
// --- APP 5: INFO SISTEMA ---
void run_info() {
while (1) {
if (poll_key() == 0x01) return;
draw_desktop_background();
draw_window(160, 110, 480, 340, "INFO SISTEMA - LUNA OS PC");
draw_text(190, 170, "Sistema: LUNA OS PC v1.0", col_accent, 2);
draw_text(190, 210, "Autore: Simone (@lunaosofficial)", col_text, 1);
draw_text(190, 240, "Motore Grafico: 800x600 32-bit", col_text, 2);
draw_text(190, 280, "Double Buffering: ATTIVO (60 FPS)", 0x00FF66, 1);
draw_text(190, 315, "Orologio Hardware: CMOS RTC x86", col_text, 1);
draw_text(190, 370, "Premi [ESC] per tornare al Desktop", 0xFFCC00, 1);
swap_buffers();
delay_cycles(400000);
}
}
// --- ENTRY POINT PRINCIPALE ---
void kernel_main(uint32_t magic, multiboot_info_t* mbi) {
(void)magic;
fb = (uint32_t*)(uintptr_t)mbi->framebuffer_addr;
pitch = mbi->framebuffer_pitch;
cambia_tema(1);
boot_animation();
while (1) {
uint8_t k = poll_key();
if (k == 0x02) run_space_dodge(); // Tasto 1
else if (k == 0x03) run_matrix(); // Tasto 2
else if (k == 0x04) run_paint();  // Tasto 3
else if (k == 0x05) run_calc();   // Tasto 4
else if (k == 0x06) run_info();   // Tasto 5
else if (k == 0x07) {             // Tasto 6 = Cambia Tema!
tema_corrente++;
if (tema_corrente > 4) tema_corrente = 1;
cambia_tema(tema_corrente);
}
draw_desktop_background();
swap_buffers();
delay_cycles(500000);
}
}
