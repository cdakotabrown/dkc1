/* Donkey Kong Country: which form each asset file has on the disk (assets_forms.h, docs/assets.md). The name's ending says it: *.bin is the ROM's bytes as
 * they are, *.wav a sample (assets_forms.c), a .png in palettes/ a list of colours. The table of the files is pc/src/assets_table.h (tools/asset_files.py).
 * Whatever the form, form_read gives exactly the ROM's bytes again, and assets.c checks them against the table's SHA-1. */
#include <string.h>
#include "assets_forms.h"

/* ---- colours: a field of 8 x 8 dots for each, 16 in a row; number i of the PNG's own list of colours is the i-th word in the ROM.
 * After colours_write and colours_read of ../dkc2/pc/src/assets_tiles.c (same author) ---- */
enum { ACROSS = 16 };
static bool colours_to_png(const uint8_t *raw, size_t size, Bytes *out) {
    Picture p;
    const int count = (int)(size / 2);
    if (size % 2 || !count || count > 256 || !picture_new(&p, 8 * ACROSS, (count + ACROSS - 1) / ACROSS * 8)) return false;
    bool ok = true;
    for (int i = 0; i < count; i++) {
        unsigned c = raw[2 * i] | raw[2 * i + 1] << 8;
        ok = ok && c < 0x8000;
        for (int k = 0; k < 3; k++) { unsigned v = c >> 5 * k & 31; p.palette[i][k] = (uint8_t)(v << 3 | v >> 2); }
        for (int y = 0; y < 8; y++) memset(p.index + (i / ACROSS * 8 + y) * p.width + i % ACROSS * 8, i, 8);
    }
    p.colours = count;
    ok = ok && png_write(&p, out);
    picture_free(&p);
    return ok;
}
static bool colours_from_png(const uint8_t *file, size_t size, Bytes *raw) {
    Picture p;
    if (!png_read(file, size, &p)) return false;
    bool ok = p.width == 8 * ACROSS && p.height == (p.colours + ACROSS - 1) / ACROSS * 8;
    for (int i = 0; ok && i < p.colours; i++) {
        unsigned c = 0;
        for (int k = 0; k < 3; k++) { unsigned v = p.palette[i][k] >> 3; ok = ok && p.palette[i][k] == (v << 3 | v >> 2); c |= v << 5 * k; }
        for (int d = 0; d < 64; d++) ok = ok && p.index[(i / ACROSS * 8 + d / 8) * p.width + i % ACROSS * 8 + d % 8] == i;     /* what one sees is what the game gets */
        bytes_u16(raw, c);
    }
    picture_free(&p);
    return ok && !raw->bad;
}

/* ---- by the name's ending ---- */
bool form_is_late(const char *name) { (void)name; return false; }       /* no file of this game needs another one to be read */
bool form_write(const char *name, const uint8_t *rom, const uint8_t *raw, size_t size, Bytes *file) {
    (void)rom;
    if (name_ends(name, ".bin")) { bytes_add(file, raw, size); return !file->bad; }
    if (name_ends(name, ".wav")) return wave_write(raw, size, file);
    return !strncmp(name, "palettes/", 9) && name_ends(name, ".png") && colours_to_png(raw, size, file);
}
bool form_read(const char *name, const uint8_t *rom, const uint8_t *file, size_t size, Bytes *raw) {
    (void)rom;
    if (name_ends(name, ".bin")) { bytes_add(raw, file, size); return !raw->bad; }
    if (name_ends(name, ".wav")) return wave_read(file, size, raw);
    return !strncmp(name, "palettes/", 9) && name_ends(name, ".png") && colours_from_png(file, size, raw);
}
