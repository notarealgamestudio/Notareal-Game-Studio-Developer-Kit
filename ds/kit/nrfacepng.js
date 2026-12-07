/* nrfacepng.js - turn any face picture into the 64x64 RGB555 "face wrap" the wrestling engine paints on a head.
 *
 * The engine's FACE section holds one 64x64 picture per wrestler as 4096 little-endian RGB555 words (8192 bytes).
 * The editor gets pixels from a canvas (a .png you upload, or a photo); this module does the resize and the packing
 * so the same code is used by the studio, the assistant and the tests.
 *
 *   NRFacePNG.fromRGBA(data, w, h, opts) -> { b64, w: 64, h: 64, bytes: 8192 }
 *   NRFacePNG.rgb555(r, g, b) -> u16
 */
(function (root) {
    'use strict';
    const F = {};
    F.SIZE = 64;
    F.rgb555 = (r, g, b) => ((r >> 3) & 31) | (((g >> 3) & 31) << 5) | (((b >> 3) & 31) << 10);
    /* any RGBA picture -> the engine's wrap. Nearest neighbour on purpose: a face is pixel art on the DS. */
    F.fromRGBA = (data, w, h, opts) => {
        opts = opts || {};
        if (!data || !w || !h) throw new Error('fromRGBA needs pixel data and a size');
        const S = F.SIZE, out = new Uint8Array(S * S * 2), bg = opts.background || null, skin = opts.skin || null;
        for (let y = 0; y < S; y++) {
            const sy = Math.min(h - 1, Math.floor(y * h / S));
            for (let x = 0; x < S; x++) {
                const sx = Math.min(w - 1, Math.floor(x * w / S)), i = (sy * w + sx) * 4;
                let r = data[i], g = data[i + 1], b = data[i + 2], a = data[i + 3];
                if (a < 24) { if (skin) { r = skin[0]; g = skin[1]; b = skin[2]; } else if (bg) { r = bg[0]; g = bg[1]; b = bg[2]; } else { r = g = b = 0; } }
                const v = F.rgb555(r, g, b), o = (y * S + x) * 2;
                out[o] = v & 255; out[o + 1] = v >> 8;
            }
        }
        const b64 = typeof Buffer !== 'undefined' ? Buffer.from(out).toString('base64')
            : btoa(Array.from(out, c => String.fromCharCode(c)).join(''));
        return { b64, w: S, h: S, bytes: out.length };
    };
    if (typeof module !== 'undefined') module.exports = F; else root.NRFacePNG = F;
})(typeof window !== 'undefined' ? window : globalThis);
