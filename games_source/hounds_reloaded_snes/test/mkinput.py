# Build an input script: list of (frame, buttons1[, buttons2]) pulses; each press lasts 3 frames.
import sys
def script(events, out):
    lines = []
    for ev in events:
        f, b = ev[0], ev[1]; b2 = ev[2] if len(ev) > 2 else '-'
        hold = ev[3] if len(ev) > 3 else 3
        lines.append('%d %s %s' % (f, b, b2)); lines.append('%d - -' % (f + hold))
    lines.sort(key=lambda l: int(l.split()[0]))
    open(out, 'w').write('\n'.join(lines) + '\n')
