/* bagcheck.js - read the DS inventory bag straight off emulator screenshots.
 *
 * Pure: takes a decoded image ({width, height, data} = RGBA bytes, the shape pngjs and canvas both
 * produce) and returns what is on the bottom screen. No emulator, no node APIs, no dependencies, so
 * the same helpers are unit-tested against synthetic frames (ds/tests/test_bagcheck.js) and used on
 * real DeSmuME captures (ds/tests/test_bag_emu.js).
 *
 * The geometry is the engine's own (ds/engine/world3d/source/main.c, hud_bottom):
 *   open bag   solid gold 220x1 border at x=18, y=36 and y=143
 *   cursor     a white '>' at x=26 on the selected row; rows start at y=52, 9 px apart
 *   counts     "X<count>" in white at x=150 on every filled row
 * The border is located by scanning for that long solid gold run, so a 1x or 2x capture, and a
 * capture of one screen or both screens, all read the same way. A capture that never shows the
 * border is reported as "the bag is not open" - the caller decides whether that is the answer it
 * wanted or a broken ROM.
 */
'use strict';

const BAG = {
    borderWidth: 220,      // px in screen space (main.c: rect(18, 36, 220, 1, gold))
    borderX: 18,
    topY: 36,
    row0Y: 52,
    rowStep: 9,
    cursorX: 26,
    countX: 150,
    rows: 8,
    panelH: 107,          // y 36 -> 143
    minRun: 180           // a real border is 220 px; short gold text runs are 40 px at most
};

const pixel = (img, x, y) => {
    const i = (y * img.width + x) * 4;
    return [img.data[i], img.data[i + 1], img.data[i + 2]];
};
const isGold = c => c[0] >= 160 && c[1] >= 120 && c[2] <= 130 && c[0] - c[2] >= 70;   // RGB15(26,22,8)
const isBright = c => c[0] >= 170 && c[1] >= 170 && c[2] >= 170;                       // RGB15(28,28,28)

/* longest run of matching pixels in one row, ignoring gaps of up to `gap` px (scaled captures can
 * drop a pixel column); returns {x0, x1, n} or null. */
function longestRun(img, y, test, gap) {
    let best = null, start = -1, last = -2, n = 0;
    const flush = () => { if (start >= 0 && (!best || last - start > best.x1 - best.x0)) best = { x0: start, x1: last, n }; start = -1; n = 0; };
    for (let x = 0; x < img.width; x++) {
        if (test(pixel(img, x, y))) {
            if (start < 0) start = x;
            last = x; n++;
        } else if (start >= 0 && x - last > gap) flush();
    }
    flush();
    return best;
}

/* The open-bag border: {x0, y, x1, scale} for the top border row, or null when the bag is closed.
 *
 * One gold line is not enough: wasteland ground and desert walls are brown, and a brown band could
 * easily pass for gold. The bag draws TWO parallel 220 px lines 107 rows apart with a dark blue-black
 * panel between them, so all three are required. That is what keeps a sand-coloured world from being
 * read as an open bag, which would make every check below worthless. */
function findBorder(img) {
    if (!img || !img.width || !img.height || !img.data) return null;
    for (let y = 0; y < img.height; y++) {
        const top = longestRun(img, y, isGold, 2);
        if (!top || top.x1 - top.x0 < BAG.minRun) continue;
        for (let s = 1; s <= 3; s++) {
            const w = top.x1 - top.x0 + 1;
            if (Math.abs(w - BAG.borderWidth * s) > 8) continue;            // not a bag-width line at this scale
            const y2 = y + BAG.panelH * s;
            if (y2 >= img.height) continue;
            const bot = longestRun(img, y2, isGold, 2);
            if (!bot || Math.abs(bot.x0 - top.x0) > 2 || Math.abs(bot.x1 - top.x1) > 2) continue;
            const mid = y + 50 * s;
            const samples = [[top.x0 + 6 * s, mid], [top.x1 - 6 * s, mid], [top.x0 + 180 * s, y + 100 * s]];
            let panel = 0;
            for (const [sx, sy] of samples) {
                if (sx < 0 || sy < 0 || sx >= img.width || sy >= img.height) continue;
                const c = pixel(img, sx, sy);
                if (c[0] < 80 && c[1] < 80 && c[2] < 140) panel++;      // RGB15(2,4,8) panel background
            }
            if (panel < 2) continue;
            return { x0: top.x0, y, x1: top.x1, scale: s };
        }
    }
    return null;
}

const bagOpen = img => !!findBorder(img);

/* Index of the row carrying the cursor '>' (0..7), or -1 when it cannot be seen. */
function cursorRow(img, border) {
    const b = border || findBorder(img);
    if (!b) return -1;
    const s = b.scale, x0 = b.x0 + Math.round((BAG.cursorX - BAG.borderX) * s), x1 = x0 + Math.round(8 * s);
    const need = Math.max(3, 2 * s * s);
    for (let i = 0; i < BAG.rows; i++) {
        const y0 = b.y + Math.round((BAG.row0Y - BAG.topY + i * BAG.rowStep) * s);
        let bright = 0;
        for (let y = y0; y < y0 + Math.round(8 * s) && y < img.height; y++)
            for (let x = x0; x < x1 && x < img.width; x++) if (isBright(pixel(img, x, y))) bright++;
        if (bright >= need) return i;
    }
    return -1;
}

/* A row's count cell ("X2"), as a stable hash plus the number of lit pixels, so a caller can say
 * "the count changed" without OCR. */
function cell(img, border, row) {
    const b = border || findBorder(img);
    if (!b) return { bright: -1, hash: 0 };
    const s = b.scale;
    const x0 = b.x0 + Math.round((BAG.countX - BAG.borderX) * s), x1 = x0 + Math.round(44 * s);
    const y0 = b.y + Math.round((BAG.row0Y - BAG.topY + row * BAG.rowStep) * s), y1 = y0 + Math.round(8 * s);
    let bright = 0, hash = 2166136261 >>> 0;
    for (let y = y0; y < y1 && y < img.height; y++)
        for (let x = x0; x < x1 && x < img.width; x++) {
            const c = pixel(img, x, y), v = isBright(c) ? 255 : 0;
            if (v) bright++;
            hash = ((hash ^ v) * 16777619) >>> 0;
        }
    return { bright, hash };
}

/* Everything the test asks about one frame. */
function describe(img) {
    const border = findBorder(img);
    if (!border) return { open: false, cursor: -1, cells: [], border: null };
    const cells = [];
    for (let i = 0; i < BAG.rows; i++) cells.push(cell(img, border, i));
    return { open: true, cursor: cursorRow(img, border), cells, border: { x0: border.x0, y: border.y, scale: border.scale } };
}

module.exports = { BAG, findBorder, bagOpen, cursorRow, cell, describe, isGold, isBright };
