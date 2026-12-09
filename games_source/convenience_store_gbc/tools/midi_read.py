"""Minimal Standard MIDI File reader (no dependencies).

read(path) -> (ticks_per_beat, tempo_changes [(tick, usec_per_beat)], notes [(start_tick, end_tick, channel, note, vel)])
"""


def _vlq(d, i):
    v = 0
    while True:
        b = d[i]
        i += 1
        v = (v << 7) | (b & 0x7F)
        if not b & 0x80:
            return v, i


def read(path):
    d = open(path, "rb").read()
    assert d[:4] == b"MThd", "not a MIDI file"
    hlen = int.from_bytes(d[4:8], "big")
    ntracks = int.from_bytes(d[10:12], "big")
    tpb = int.from_bytes(d[12:14], "big")
    i = 8 + hlen
    tempos, notes = [], []
    for _ in range(ntracks):
        assert d[i:i + 4] == b"MTrk"
        ln = int.from_bytes(d[i + 4:i + 8], "big")
        j, end = i + 8, i + 8 + ln
        t, status, on = 0, 0, {}
        while j < end:
            dt, j = _vlq(d, j)
            t += dt
            b = d[j]
            if b == 0xFF:
                typ = d[j + 1]
                ml, j = _vlq(d, j + 2)
                if typ == 0x51:
                    tempos.append((t, int.from_bytes(d[j:j + 3], "big")))
                j += ml
                continue
            if b in (0xF0, 0xF7):
                ml, j = _vlq(d, j + 1)
                j += ml
                continue
            if b & 0x80:
                status = b
                j += 1
            kind, ch = status & 0xF0, status & 0x0F
            if kind in (0xC0, 0xD0):
                j += 1
                continue
            a, v = d[j], d[j + 1]
            j += 2
            if kind == 0x90 and v > 0:
                on.setdefault((ch, a), []).append((t, v))
            elif kind == 0x80 or (kind == 0x90 and v == 0):
                st = on.get((ch, a))
                if st:
                    s, vel = st.pop(0)
                    notes.append((s, t, ch, a, vel))
        i = end
    if not tempos:
        tempos = [(0, 500000)]
    tempos.sort()
    notes.sort()
    return tpb, tempos, notes


def tick_to_sec(tick, tpb, tempos):
    sec, last_t, us = 0.0, 0, tempos[0][1]
    for t, u in tempos:
        if t > tick:
            break
        sec += (t - last_t) * us / tpb / 1e6
        last_t, us = t, u
    return sec + (tick - last_t) * us / tpb / 1e6


if __name__ == "__main__":
    import sys
    from collections import Counter
    for p in sys.argv[1:]:
        tpb, tempos, notes = read(p)
        end = max(n[1] for n in notes)
        chans = Counter(n[2] for n in notes)
        print(p.split("/")[-1][:40], "tpb", tpb, "bpm", [round(60e6 / u, 1) for _, u in tempos[:3]],
              "len %.1fs" % tick_to_sec(end, tpb, tempos), "notes", len(notes), "chans", dict(chans),
              "range", min(n[3] for n in notes), max(n[3] for n in notes))
        # polyphony profile
        ev = sorted([(n[0], 1) for n in notes] + [(n[1], -1) for n in notes])
        cur = mx = 0
        hist = Counter()
        for _, d in ev:
            cur += d
            mx = max(mx, cur)
        # sampled polyphony at 16th steps
        step = tpb // 4
        for s in range(0, end, step):
            hist[sum(1 for n in notes if n[0] <= s < n[1])] += 1
        print("   max poly", mx, "poly hist", sorted(hist.items())[:8])
