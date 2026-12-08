/* nrimport.js - one import pipeline for pictures, hero sheets, faces, sounds, MIDI and models (WP-1.7).
   Every importer takes the original file's bytes (and, for pictures, the decoded RGBA) and returns the same record:
     { id, kind, original:{name,size,hash,data?}, converted:{...}, settings, warnings:[plain sentences], ok }
   The original is kept next to the converted result (data = base64 up to 2 MB; larger files keep name, size and hash only and
   say so in a warning), so the studio can re-convert with other settings later. Nothing is thrown away silently: every change
   the converter makes to what you gave it is a warning. NRImport.add(P, record) stores records in P.imports (keyed by id).
   Importers: image, hero (144x16 sheet, 9 poses), face (64x64 wrap), sound (WAV), midi, model (OBJ). Add one with NRImport.register. */
(function (root) {
    'use strict';
    const I = {}, node = typeof require === 'function' && typeof module !== 'undefined', IMP = {};
    const req = n => node ? require('./' + n) : root[{ 'nrfacepng.js': 'NRFacePNG', 'nrmidi.js': 'NRMidi', 'nrassets.js': 'NRAssets' }[n]];
    I.KEEP_LIMIT = 2 * 1024 * 1024;
    const hash = u8 => { let h = 0x811c9dc5; for (let i = 0; i < u8.length; i++) { h ^= u8[i]; h = Math.imul(h, 16777619) >>> 0; } return h.toString(16).padStart(8, '0'); };
    const b64 = u8 => typeof Buffer !== 'undefined' ? Buffer.from(u8).toString('base64') : btoa(String.fromCharCode.apply(null, u8));
    I.register = (kind, fn) => { IMP[kind] = fn; }; I.kinds = () => Object.keys(IMP);
    const colours = (data, n) => { const s = new Set(); for (let i = 0; i < n; i++) if (data[i * 4 + 3] >= 24) s.add(data[i * 4] << 16 | data[i * 4 + 1] << 8 | data[i * 4 + 2]); return s.size; };
    /* input: { name, bytes:Uint8Array, image?:{w,h,data}, settings? } */
    I.run = (kind, input) => {
        const fn = IMP[kind]; if (!fn) throw new Error('no importer for "' + kind + '" (have: ' + I.kinds().join(', ') + ')');
        const bytes = input.bytes instanceof Uint8Array ? input.bytes : new Uint8Array(input.bytes || []), warnings = [], settings = input.settings || {};
        const rec = { id: 'imp_' + hash(bytes) + '_' + kind, kind, original: { name: input.name || 'unnamed', size: bytes.length, hash: hash(bytes) }, converted: null, settings, warnings, ok: false };
        if (bytes.length <= I.KEEP_LIMIT) rec.original.data = b64(bytes); else warnings.push('The original (' + Math.round(bytes.length / 1024) + ' KB) is larger than ' + I.KEEP_LIMIT / 1024 + ' KB, so only its name, size and fingerprint are kept; keep your own copy to re-convert.');
        try { rec.converted = fn(Object.assign({}, input, { bytes, settings }), warnings); rec.ok = !!rec.converted; } catch (e) { warnings.push('Could not convert: ' + e.message); }
        return rec;
    };
    I.add = (P, rec) => { P.imports = P.imports && typeof P.imports === 'object' ? P.imports : {}; P.imports[rec.id] = rec; return rec.id; };
    I.reconvert = (rec, settings) => { if (!rec.original || !rec.original.data) throw new Error('the original was not kept, so it cannot be converted again'); const u8 = Uint8Array.from(typeof Buffer !== 'undefined' ? Buffer.from(rec.original.data, 'base64') : atob(rec.original.data).split('').map(c => c.charCodeAt(0))); return I.run(rec.kind, { name: rec.original.name, bytes: u8, image: null, settings: Object.assign({}, rec.settings, settings) }); };

    I.register('image', (inp, w) => {
        const im = inp.image; if (!im || !im.w || !im.h) throw new Error('this picture was not decoded (pass image:{w,h,data})');
        const n = im.w * im.h, c = colours(im.data, n); let transparent = 0; for (let i = 0; i < n; i++) if (im.data[i * 4 + 3] < 24) transparent++;
        if (im.w % 8 || im.h % 8) w.push('The size ' + im.w + 'x' + im.h + ' is not a multiple of 8, so it will not line up with console tiles.');
        if (c > 256) w.push('It has ' + c + ' colours; consoles hold 4 to 256 per picture, so it will be reduced when exported.');
        if (transparent) w.push(Math.round(100 * transparent / n) + '% of it is transparent; the transparent pixels become the console\'s see-through colour.');
        return { w: im.w, h: im.h, colours: c, transparentPixels: transparent };
    });
    I.register('hero', (inp, w) => {
        const im = inp.image; if (!im) throw new Error('this picture was not decoded');
        if (im.h !== 16 || (im.w !== 144 && im.w !== 64)) throw new Error('a hero sheet must be 144x16 (9 poses) or 64x16 (4 frames); this one is ' + im.w + 'x' + im.h);
        if (im.w === 64) w.push('A 64x16 sheet has 4 frames; the 9-pose engine will reuse them for the missing poses.');
        const F = req('nrfacepng.js'), out = new Uint8Array((im.w / 16) * 256 * 2); let o = 0;
        for (let f = 0; f < im.w / 16; f++) for (let y = 0; y < 16; y++) for (let x = 0; x < 16; x++) { const i = (y * im.w + f * 16 + x) * 4, a = im.data[i + 3] >= 24; const v = a ? (F.rgb555(im.data[i], im.data[i + 1], im.data[i + 2]) | 0x8000) : 0; out[o++] = v & 255; out[o++] = v >> 8; }
        const cols = colours(im.data, im.w * im.h); if (cols > 15) w.push('The hero uses ' + cols + ' colours; the small consoles keep 15, so it will be reduced there.');
        return { poses: im.w / 16, rgb555: b64(out), colours: cols };
    });
    I.register('face', (inp, w) => {
        const im = inp.image; if (!im) throw new Error('this picture was not decoded');
        if (Math.abs(im.w / im.h - 1) > 0.15) w.push('The picture is not square (' + im.w + 'x' + im.h + '); it will be stretched to fit the 64x64 face.');
        if (im.w < 64 || im.h < 64) w.push('The picture is smaller than 64x64, so the face will look blocky.');
        const F = req('nrfacepng.js'), r = F.fromRGBA(im.data, im.w, im.h, inp.settings); return { size: F.SIZE, wrap: r };
    });
    I.register('sound', (inp, w) => {
        const u = inp.bytes, dv = new DataView(u.buffer, u.byteOffset, u.length);
        if (u.length < 44 || String.fromCharCode(...u.subarray(0, 4)) !== 'RIFF' || String.fromCharCode(...u.subarray(8, 12)) !== 'WAVE') throw new Error('only WAV files are supported (this is not a RIFF/WAVE file)');
        let p = 12, fmt = null, dataLen = 0; while (p + 8 <= u.length) { const id = String.fromCharCode(...u.subarray(p, p + 4)), len = dv.getUint32(p + 4, true); if (id === 'fmt ') fmt = { tag: dv.getUint16(p + 8, true), ch: dv.getUint16(p + 10, true), rate: dv.getUint32(p + 12, true), bits: dv.getUint16(p + 22, true) }; if (id === 'data') { dataLen = len; break; } p += 8 + len + (len & 1); }
        if (!fmt) throw new Error('the WAV has no fmt chunk'); if (fmt.tag !== 1) throw new Error('only uncompressed PCM WAV is supported (format tag ' + fmt.tag + ')');
        const secs = dataLen / (fmt.rate * fmt.ch * fmt.bits / 8);
        if (fmt.ch > 1) w.push('It is stereo; consoles play mono samples, so the channels will be mixed.');
        if (fmt.rate > 22050) w.push('Sample rate ' + fmt.rate + ' Hz is high; it will be lowered to 22050 Hz or less for the ROM.');
        if (fmt.bits > 16) w.push(fmt.bits + '-bit audio will be reduced to 16-bit.');
        if (secs > 8) w.push('It is ' + secs.toFixed(1) + ' seconds long; long samples use a lot of cartridge space.');
        return { channels: fmt.ch, rate: fmt.rate, bits: fmt.bits, seconds: +secs.toFixed(2) };
    });
    I.register('midi', (inp, w) => {
        const M = req('nrmidi.js'), mid = M.parse(inp.bytes), tracks = (mid.tracks || []).filter(t => t.count > 0);
        if (!tracks.length) throw new Error('the MIDI has no notes');
        if (tracks.length > 7) w.push('It has ' + tracks.length + ' note tracks; the song format has 7 voices, so extra tracks will be merged or dropped.');
        return { tracks: tracks.length, notes: (mid.notes || []).length };
    });
    I.register('model', (inp, w) => {
        const txt = new TextDecoder().decode(inp.bytes); let v = 0, f = 0, uv = 0; for (const l of txt.split('\n')) { if (l.startsWith('v ')) v++; else if (l.startsWith('vt ')) uv++; else if (l.startsWith('f ')) { const n = l.trim().split(/\s+/).length - 1; f += Math.max(1, n - 2); } }
        if (!v || !f) throw new Error('no vertices or faces found (only Wavefront .obj text files are supported)');
        if (f > 400) w.push('It has ' + f + ' triangles; the DS, N64 and PlayStation 3D engines run best under about 400 per object.');
        if (!uv) w.push('It has no texture coordinates, so it will be drawn with flat colours.');
        return { vertices: v, triangles: f, hasUVs: uv > 0 };
    });
    if (typeof module !== 'undefined') module.exports = I; else root.NRImport = I;
})(typeof window !== 'undefined' ? window : globalThis);
