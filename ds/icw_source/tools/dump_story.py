#!/usr/bin/env python3
"""Dump the ICW storyline to a readable document.

The story scripts live in two places: the chapter 1-2 scenes are C macros in
source/story.c, and chapters 3-8 are generated arrays in source/story_gen.h.
This tool parses both, follows the branch/goto labels, and writes one document
that lists, for every playable story: each chapter, its title, all dialogue in
order, every choice with both answers, and every match with its win and loss
scenes.

    python3 tools/dump_story.py                       # writes ../docs/ICW_STORYLINE.md
    python3 tools/dump_story.py --docx ../downloads/ICW_STORYLINE.docx
"""
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
SOURCE = os.path.join(HERE, '..', 'source')
DOCS = os.path.join(HERE, '..', '..', 'docs')

NAMES = {
    'C_STEVE': 'STEVE', 'C_AUSTIN': 'AUSTIN', 'C_VIPER': 'VIPER', 'C_JOE': 'JOE',
    'C_MICHELLE': 'MICHELLE', 'C_DANNY': 'DANNY', 'C_REBECCA': 'REBECCA', 'C_CLIFF': 'CLIFF',
    'C_SQUID': 'SQUID', 'C_VANE': 'DR. VANE', 'C_THIEF': 'THE THIEF', 'C_MONTE': 'MONTE',
    'C_CAW': 'YOU',
}

# story path -> (heading, [(array name, chapter number), ...]); mirrors story_run() in story.c
STORIES = [
    ('STEVE', [('CH1_STEVE', 1), ('CH2_STEVE', 2)] + [('G_steve_%d' % n, n) for n in range(3, 9)]),
    ('REBECCA', [('G_rebecca_%d' % n, n) for n in range(1, 9)]),
    ('AUSTIN', [('CH1_AUSTIN', 1), ('CH2_AUSTIN', 2)] + [('G_austin_%d' % n, n) for n in range(3, 9)]),
    ('JOE', [('G_joe_%d' % n, n) for n in range(1, 9)]),
    ('SQUID', [('G_squid_%d' % n, n) for n in range(1, 9)]),
    ('MICHELLE', [('G_michelle_%d' % n, n) for n in range(1, 9)]),
    ('DR. VANE', [('G_vane_%d' % n, n) for n in range(1, 5)]),
    ('MONTE', [('G_monte_%d' % n, n) for n in range(1, 5)]),
    ('YOUR WRESTLER (MALE)', [('CH1_CAW_M', 1), ('CH2_CAW_M', 2)] + [('G_cawm_%d' % n, n) for n in range(3, 9)]),
    ('YOUR WRESTLER (FEMALE)', [('CH1_CAW_F', 1), ('CH2_CAW_F', 2)] + [('G_cawf_%d' % n, n) for n in range(3, 9)]),
]


# ------------------------------------------------------------------ C parsing
def split_top(text):
    """Split on commas that are not inside braces, parentheses or a string."""
    parts, cur, depth, string, esc = [], '', 0, False, False
    for ch in text:
        if string:
            cur += ch
            if esc:
                esc = False
            elif ch == '\\':
                esc = True
            elif ch == '"':
                string = False
            continue
        if ch == '"':
            string = True
        elif ch in '({':
            depth += 1
        elif ch in ')}':
            depth -= 1
        elif ch == ',' and depth == 0:
            parts.append(cur.strip())
            cur = ''
            continue
        cur += ch
    if cur.strip():
        parts.append(cur.strip())
    return parts


def c_string(tok):
    tok = tok.strip()
    if tok.startswith('{'):
        tok = tok[1:-1].strip()
    if not tok.startswith('"'):
        return ''
    body = tok[1:tok.rindex('"')]
    return body.replace('\\"', '"').replace('\\\\', '\\').replace('\\n', '\n')


def c_int(tok):
    tok = tok.strip()
    try:
        return int(tok, 0)
    except ValueError:
        return 0


def parse_arrays(text):
    arrays = {}
    for m in re.finditer(r'static const Cmd (\w+)\[\] = \{(.*?)\n\};', text, re.S):
        arrays[m.group(1)] = parse_body(m.group(2))
    return arrays


def parse_body(body):
    ops = []
    for entry in split_top(body):
        entry = entry.strip()
        if not entry:
            continue
        if entry.startswith('{') and 'OP_' in entry:
            fields = split_top(entry.strip()[1:-1].strip())
            op = fields[0].strip()
            ops.append({
                'op': op,
                'a': c_int(fields[1]) if len(fields) > 1 else 0,
                'b': c_int(fields[2]) if len(fields) > 2 else 0,
                'c': c_int(fields[3]) if len(fields) > 3 else 0,
                'd': c_int(fields[4]) if len(fields) > 4 else 0,
                's1': c_string(fields[5]) if len(fields) > 5 else '',
                's2': c_string(fields[6]) if len(fields) > 6 else '',
                'at': fields[1].strip() if len(fields) > 1 else '0',
                'bt': fields[2].strip() if len(fields) > 2 else '0',
            })
        elif entry.startswith('K_'):
            ops.extend(expand_macro(entry))
    return ops


def expand_macro(entry):
    name = entry[:entry.index('(')]
    inner = entry[entry.index('(') + 1:entry.rindex(')')]
    a = split_top(inner)

    def num(i):
        return c_int(a[i]) if len(a) > i else 0

    def txt(i):
        return c_string(a[i]) if len(a) > i else ''

    def one(op, **kw):
        d = {'op': op, 'a': 0, 'b': 0, 'c': 0, 'd': 0, 's1': '', 's2': '', 'at': '0', 'bt': '0'}
        d.update(kw)
        return [d]

    if name == 'K_TITLE':
        return one('OP_TITLE', a=num(0), s1=txt(1), s2=txt(2))
    if name == 'K_LOC':
        return one('OP_LOC', a=num(0))
    if name == 'K_CHAR':
        return [{'op': 'OP_CHAR', 'a': num(0), 'b': 0, 'c': num(2), 'd': num(3), 's1': '', 's2': '',
                 'at': str(num(0)), 'bt': a[1].strip() if len(a) > 1 else '0'},
                {'op': 'OP_POSE', 'a': num(0), 'b': 0, 'c': num(4), 'd': 1, 's1': '', 's2': '',
                 'at': str(num(0)), 'bt': '0'}]
    if name == 'K_POSE':
        return one('OP_POSE', a=num(0), b=num(1))
    if name == 'K_WALK':
        return one('OP_WALK', a=num(0), b=num(1), c=num(2))
    if name == 'K_SAY':
        return one('OP_MSG', a=num(0), b=-1, s1=txt(1))
    if name == 'K_SAYTO':
        return one('OP_MSG', a=num(0), b=num(1), s1=txt(2))
    if name == 'K_NARR':
        return one('OP_NARR', s1=txt(0))
    if name == 'K_BRANCH':
        return one('OP_BRANCH', s1=txt(0), s2=txt(1))
    if name == 'K_IFB':
        return one('OP_IFB', a=num(0), b=num(1))
    if name == 'K_ALIGN':
        return one('OP_ALIGN', a=num(0))
    if name == 'K_GOAL':
        return one('OP_GOAL', s1=txt(0))
    if name == 'K_MATCH':
        return one('OP_MATCH', a=0, at=a[0].strip() if a else '0', bt='0')
    if name == 'K_IFWIN':
        return one('OP_IFWIN', a=num(0))
    if name == 'K_GOTO':
        return one('OP_GOTO', a=num(0))
    if name == 'K_LABEL':
        return one('OP_LABEL', a=num(0))
    if name == 'K_MONEY':
        return one('OP_MONEY', a=num(0))
    if name == 'K_HIDE':
        return one('OP_HIDE', a=num(0))
    if name == 'K_ENDCH':
        return one('OP_ENDCH', a=num(0))
    if name == 'K_END':
        return one('OP_END', a=num(0))
    raise SystemExit('unknown macro ' + name)


def cast_name(tok, slots):
    tok = tok.strip()
    if tok in NAMES:
        return NAMES[tok]
    if tok in slots:
        return slots[tok]
    return tok


# ------------------------------------------------------------------ rendering
class Doc:
    def __init__(self):
        self.blocks = []

    def h(self, level, text):
        self.blocks.append(('h%d' % level, text))

    def p(self, text):
        self.blocks.append(('p', text))

    def q(self, text):
        self.blocks.append(('q', text))

    def b(self, text):
        self.blocks.append(('bullet', text))

    def say(self, who, text):
        self.blocks.append(('say', (who, text)))


def label_index(ops, label, start, stop):
    for i in range(start, stop):
        if ops[i]['op'] == 'OP_LABEL' and ops[i]['a'] == label:
            return i
    return None


IFOPS = ('OP_IFB', 'OP_IFWIN', 'OP_IFHEEL')


def if_parts(ops, pc, stop):
    """Find where an if-block falls through and where its label block ends.

    The scripts nest one branch inside another, so a plain scan for the next
    GOTO stops too early. Nested if-blocks are skipped whole.
    """
    lab = ops[pc]['b'] if ops[pc]['op'] == 'OP_IFB' else ops[pc]['a']
    i_b = label_index(ops, lab, pc + 1, stop)
    if i_b is None:
        return None
    i_goto, i = None, pc + 1
    while i < i_b:
        o = ops[i]['op']
        if o in IFOPS or o == 'OP_BRANCH':
            inner = if_parts(ops, i + 1 if o == 'OP_BRANCH' else i, i_b)
            if inner and inner['join'] is not None and inner['join'] > i:
                i = inner['join']
                continue
            i += 1
            continue
        if o == 'OP_GOTO':
            i_goto = i
            break
        i += 1
    i_join = None
    if i_goto is not None:
        i_join = label_index(ops, ops[i_goto]['a'], i_b + 1, stop)
    return {
        'fall_start': pc + 1,
        'fall_end': i_goto if i_goto is not None else i_b,
        'else_start': i_b + 1,
        'else_end': i_join if i_join is not None else stop,
        'join': i_join if i_join is not None else stop,
    }


def align_note(ops, start, stop):
    points = sum(o['a'] for o in ops[start:stop] if o['op'] == 'OP_ALIGN')
    if points > 0:
        return '  (face +%d)' % points
    if points < 0:
        return '  (heel %d)' % points
    return ''


def walk(ops, start, stop, out, slots):
    pc = start
    while pc < stop:
        op = ops[pc]['op']
        if op == 'OP_BRANCH':
            ifb = ops[pc + 1] if pc + 1 < stop else None
            if not ifb or ifb['op'] != 'OP_IFB':
                pc += 1
                continue
            parts = if_parts(ops, pc + 1, stop)
            if not parts:
                pc += 1
                continue
            parts['fall_start'] = pc + 2
            out.p('CHOICE — %s%s  /  %s%s' % (ops[pc]['s1'], align_note(ops, pc + 2, parts['fall_end']),
                                             ops[pc]['s2'], align_note(ops, parts['else_start'], parts['else_end'])))
            out.p('If %s:' % ops[pc]['s1'].lower())
            walk(ops, parts['fall_start'], parts['fall_end'], out, slots)
            out.p('If %s:' % ops[pc]['s2'].lower())
            walk(ops, parts['else_start'], parts['else_end'], out, slots)
            pc = parts['join']
            continue
        if op in ('OP_IFWIN', 'OP_IFHEEL'):
            parts = if_parts(ops, pc, stop)
            if not parts:
                pc += 1
                continue
            if op == 'OP_IFWIN':
                first, second = 'IF YOU LOSE', 'IF YOU WIN'
            else:
                first, second = 'IF YOU ARE A FACE', 'IF YOU ARE A HEEL'
            out.p('**%s:**' % first)
            walk(ops, parts['fall_start'], parts['fall_end'], out, slots)
            out.p('**%s:**' % second)
            walk(ops, parts['else_start'], parts['else_end'], out, slots)
            pc = parts['join']
            continue
        if op == 'OP_MSG':
            who = slots.get(str(ops[pc]['a']), '?')
            out.say(who, ops[pc]['s1'])
        elif op == 'OP_NARR':
            out.q(ops[pc]['s1'])
        elif op == 'OP_GOAL':
            out.b('Goal: ' + ops[pc]['s1'])
        elif op == 'OP_MATCH':
            out.p('**MATCH: YOU vs %s**' % cast_name(ops[pc]['at'], slots))
        elif op == 'OP_MONEY':
            out.b('Purse: $%d' % ops[pc]['a'])
        elif op == 'OP_TITLE':
            pass
        elif op in ('OP_ENDCH', 'OP_END', 'OP_FIN'):
            pass
        elif op == 'OP_GOTO':
            i = label_index(ops, ops[pc]['a'], pc + 1, stop)
            pc = i if i is not None else stop
            continue
        elif op == 'OP_CHAR':
            slots[str(ops[pc]['a'])] = cast_name(ops[pc]['bt'], slots)
        pc += 1


def scene_info(ops):
    title, quote, chapter, matches = '', '', 0, 0
    for o in ops:
        if o['op'] == 'OP_TITLE':
            title, quote, chapter = o['s1'], o['s2'], o['a']
            break
    matches = sum(1 for o in ops if o['op'] == 'OP_MATCH')
    return title, quote, chapter, max(matches, 1)


def build():
    arrays = {}
    for name in ('story.c', 'story_gen.h'):
        with open(os.path.join(SOURCE, name), encoding='utf-8') as fh:
            arrays.update(parse_arrays(fh.read()))

    doc = Doc()
    doc.h(1, 'ICW — the full storyline')
    doc.p('Every playable story in the game: each chapter, all dialogue in order, every choice with both answers, '
          'and every match with what happens if you win and if you lose.')
    doc.p('Generated from ds/icw_source/source/story.c and ds/icw_source/source/story_gen.h by '
          'ds/icw_source/tools/dump_story.py. Story text marked "YOU" is your own wrestler; the male and female '
          'rookie stories are written separately, so they are listed as two stories.')

    # summary
    doc.h(2, 'Summary')
    total_ch, total_m = 0, 0
    for heading, scenes in STORIES:
        ch = m = 0
        for arr, _ in scenes:
            _, _, _, c = scene_info(arrays[arr])
            ch += 1
            m += c
        total_ch += ch
        total_m += m
        doc.b('%s — %d chapters, %d matches' % (heading, ch, m))
    doc.p('%d stories, %d chapters, %d matches.' % (len(STORIES), total_ch, total_m))

    doc.h(2, 'How a chapter runs')
    doc.b('Each chapter opens with a title card and a line of dialogue under it.')
    doc.b('You talk, then choose. A choice gives face points or heel points, and it changes the next lines.')
    doc.b('A goal line sends you into the town. When you enter the ICW ARENA the match starts.')
    doc.b('The match has its own ending scene for a win and for a loss, so both are listed.')
    doc.b('Chapter 8 ends the story and unlocks a reward. Dr. Vane and Monte have 4 chapters each.')

    for heading, scenes in STORIES:
        doc.h(2, heading)
        order = []
        for arr, number in scenes:
            for o in arrays.get(arr, []):
                if o['op'] == 'OP_MATCH':
                    order.append('Ch%d vs %s' % (number, NAMES.get(o['at'], o['at'])))
        doc.b('Matches in order: ' + ', '.join(order))
        for arr, number in scenes:
            ops = arrays.get(arr)
            if not ops:
                continue
            title, quote, chapter, _ = scene_info(ops)
            doc.h(3, 'Chapter %d — %s' % (chapter, title))
            if quote:
                doc.p('*%s*' % quote)
            slots = {}
            walk(ops, 0, len(ops), doc, slots)
            last = ops[-1]['op']
            if last == 'OP_FIN':
                doc.p('**THE END — story complete.**')
            elif last == 'OP_ENDCH':
                doc.p('**END OF CHAPTER %d**' % (ops[-1]['a'] or chapter))
            doc.p('')
    return doc


# ------------------------------------------------------------------ writers
INLINE_BOLD = re.compile(r'\*\*(.+?)\*\*')


def to_markdown(doc):
    lines = []
    for kind, value in doc.blocks:
        if kind == 'h1':
            lines += ['# ' + value, '']
        elif kind == 'h2':
            lines += ['## ' + value, '']
        elif kind == 'h3':
            lines += ['### ' + value, '']
        elif kind == 'q':
            lines += ['> ' + value, '']
        elif kind == 'bullet':
            lines.append('- ' + value)
        elif kind == 'say':
            who, text = value
            lines += ['**%s:** %s' % (who, text), '']
        else:
            lines += [value, '']
        if kind == 'bullet':
            lines += ['']
    out = ''
    for line in lines:
        if line == '' and out.endswith('\n\n'):
            continue
        out += line + '\n'
    return out


def xml_escape(text):
    return (text.replace('&', '&amp;').replace('<', '&lt;').replace('>', '&gt;')
                .replace('"', '&quot;'))


def docx_runs(text, bold=False, italic=False, size=None, color=None):
    runs = []
    pos = 0
    for m in INLINE_BOLD.finditer(text):
        if m.start() > pos:
            runs.append((text[pos:m.start()], bold, italic))
        runs.append((m.group(1), True, italic))
        pos = m.end()
    if pos < len(text):
        runs.append((text[pos:], bold, italic))
    out = []
    for chunk, is_bold, is_italic in runs:
        if not chunk:
            continue
        props = ''
        if is_bold:
            props += '<w:b/>'
        if is_italic:
            props += '<w:i/>'
        if color:
            props += '<w:color w:val="%s"/>' % color
        if size:
            props += '<w:sz w:val="%d"/><w:szCs w:val="%d"/>' % (size, size)
        out.append('<w:r>%s<w:t xml:space="preserve">%s</w:t></w:r>'
                   % ('<w:rPr>%s</w:rPr>' % props if props else '', xml_escape(chunk)))
    return ''.join(out)


def to_docx(doc, path):
    import zipfile

    body = []
    for kind, value in doc.blocks:
        if kind == 'h1':
            body.append('<w:p><w:pPr><w:spacing w:before="0" w:after="240"/></w:pPr>%s</w:p>'
                        % docx_runs(value, bold=True, size=40, color='1F3864'))
        elif kind == 'h2':
            body.append('<w:p><w:pPr><w:pBdr><w:bottom w:val="single" w:sz="6" w:color="BF9000"/>'
                        '</w:pBdr><w:spacing w:before="360" w:after="120"/></w:pPr>%s</w:p>'
                        % docx_runs(value, bold=True, size=30, color='1F3864'))
        elif kind == 'h3':
            body.append('<w:p><w:pPr><w:spacing w:before="240" w:after="80"/></w:pPr>%s</w:p>'
                        % docx_runs(value, bold=True, size=24, color='7F6000'))
        elif kind == 'q':
            body.append('<w:p><w:pPr><w:ind w:left="360"/></w:pPr>%s</w:p>' % docx_runs(value, italic=True))
        elif kind == 'bullet':
            body.append('<w:p><w:pPr><w:ind w:left="360" w:hanging="180"/></w:pPr>%s</w:p>'
                        % docx_runs('\u2022 ' + value))
        elif kind == 'say':
            who, text = value
            body.append('<w:p><w:pPr><w:spacing w:after="60"/><w:ind w:left="180"/></w:pPr>%s%s</w:p>'
                        % (docx_runs(who + ':', bold=True, color='7F6000'), docx_runs(' ' + text)))
        else:
            if value:
                body.append('<w:p>%s</w:p>' % docx_runs(value))
            else:
                body.append('<w:p/>')

    document = (
        '<?xml version="1.0" encoding="UTF-8" standalone="yes"?>'
        '<w:document xmlns:w="http://schemas.openxmlformats.org/wordprocessingml/2006/main">'
        '<w:body>%s<w:sectPr><w:pgSz w:w="11906" w:h="16838"/>'
        '<w:pgMar w:top="1134" w:right="1134" w:bottom="1134" w:left="1134"/></w:sectPr>'
        '</w:body></w:document>' % ''.join(body))

    content_types = (
        '<?xml version="1.0" encoding="UTF-8" standalone="yes"?>'
        '<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types">'
        '<Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/>'
        '<Default Extension="xml" ContentType="application/xml"/>'
        '<Override PartName="/word/document.xml" ContentType="application/vnd.openxmlformats-officedocument.'
        'wordprocessingml.document.main+xml"/>'
        '<Override PartName="/word/styles.xml" ContentType="application/vnd.openxmlformats-officedocument.'
        'wordprocessingml.styles+xml"/>'
        '</Types>')

    rels = (
        '<?xml version="1.0" encoding="UTF-8" standalone="yes"?>'
        '<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">'
        '<Relationship Id="rId1" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/'
        'officeDocument" Target="word/document.xml"/></Relationships>')

    doc_rels = (
        '<?xml version="1.0" encoding="UTF-8" standalone="yes"?>'
        '<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">'
        '<Relationship Id="rId1" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/'
        'styles" Target="styles.xml"/></Relationships>')

    styles = (
        '<?xml version="1.0" encoding="UTF-8" standalone="yes"?>'
        '<w:styles xmlns:w="http://schemas.openxmlformats.org/wordprocessingml/2006/main">'
        '<w:docDefaults><w:rPrDefault><w:rPr><w:rFonts w:ascii="Calibri" w:hAnsi="Calibri"/>'
        '<w:sz w:val="22"/></w:rPr></w:rPrDefault>'
        '<w:pPrDefault><w:pPr><w:spacing w:after="120" w:line="264" w:lineRule="auto"/></w:pPr></w:pPrDefault>'
        '</w:docDefaults></w:styles>')

    with zipfile.ZipFile(path, 'w', zipfile.ZIP_DEFLATED) as zf:
        zf.writestr('[Content_Types].xml', content_types)
        zf.writestr('_rels/.rels', rels)
        zf.writestr('word/document.xml', document)
        zf.writestr('word/_rels/document.xml.rels', doc_rels)
        zf.writestr('word/styles.xml', styles)


def main(argv):
    doc = build()
    md_path = os.path.join(DOCS, 'ICW_STORYLINE.md')
    docx_path = None
    if '--docx' in argv:
        docx_path = argv[argv.index('--docx') + 1]
    with open(md_path, 'w', encoding='utf-8') as fh:
        fh.write(to_markdown(doc))
    print('wrote %s (%d blocks)' % (md_path, len(doc.blocks)))
    if docx_path:
        to_docx(doc, docx_path)
        print('wrote %s (%d bytes)' % (docx_path, os.path.getsize(docx_path)))


if __name__ == '__main__':
    main(sys.argv[1:])
