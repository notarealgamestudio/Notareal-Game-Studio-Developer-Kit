#!/usr/bin/env python3
"""Bundles the editor into one offline HTML file: kit core, library (data URLs), gzipped engine ROM, Technique Library."""
import base64, gzip, hashlib, json, os, sqlite3, mimetypes
K = os.environ.get('NR_KIT_DIR') or os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ROOT = os.path.dirname(K.rstrip('/'))
def gz(rel, default=b''):
    # Optional assets (the mini console ROMs, for example) can be absent from a trimmed checkout.
    p = os.path.join(ROOT, rel)
    return gzip.compress(open(p, 'rb').read(), 9) if os.path.exists(p) else gzip.compress(default, 9)
lib = json.load(open(f'{K}/library/library.json'))
files = {}
def add(p):
    mt = 'audio/wav' if p.endswith('.wav') else 'image/png'
    files[p] = f'data:{mt};base64,' + base64.b64encode(open(f'{K}/library/{p}', 'rb').read()).decode()
for t in lib['tilesets']: add(t['png'])
for b in lib['backgrounds']: add(b['png'])
for _k, _v in lib.get('assetpack', {}).items():
    for _e in _v: add(_e['png'])
for w in lib.get('worldsets', []): add(w['png'])
for s in lib['sprites']:
    add(s['png'])
    if s.get('topdown'): add(s['topdown'])
for s in lib['sfx']: add(s['wav'])
for s in lib['songs']: s['data'] = json.load(open(f"{K}/library/{s['json']}"))
lib['files'] = files
lib['measured_motion'] = json.load(open(f'{K}/library/measured_motion.json'))
rom = gzip.compress(open(f'{K}/engine/side2d/nr_side2d.nds', 'rb').read(), 9)
prom = gzip.compress(open(f'{K}/engine/puzzle/nr_puzzle.nds', 'rb').read(), 9)
arcrom = gzip.compress(open(f'{K}/engine/arcade/nr_arcade.nds', 'rb').read(), 9)
mhrom = gzip.compress(open(f'{K}/engine/gb_moonlight/moonlight-holler.gb', 'rb').read(), 9)
mhdlg = open(f'{K}/presets/mh_dialog.json').read()
wrrom = gzip.compress(open(f'{K}/engine/wrestling/nr_wrestling.nds', 'rb').read(), 9)
skrom = gzip.compress(open(f'{K}/engine/skate3d/nr_skate3d.nds', 'rb').read(), 9)
sk64rom = gzip.compress(open(f'{K}/engine/skate64/nr_skate64_n64.z64', 'rb').read(), 9)
brrom = gzip.compress(open(f'{K}/engine/bracelet/nr_bracelet.nds','rb').read(),9)
gsrom = gzip.compress(open(f'{K}/engine/godsim/nr_godsim.nds','rb').read(),9)
mlrom = gzip.compress(open(f'{K}/engine/moonlight3d/nr_moonlight3d.nds','rb').read(),9)
dsg = {k: gzip.compress(open(f'{K}/engine/{d}/{n}.nds','rb').read(),9) for k, d, n in [('ds_kart','kart','nr_kart'),('ds_baseball','baseball','nr_baseball'),('ds_basketball','basketball','nr_basketball'),('ds_jobsim','jobsim','nr_jobsim'),('ds_rail','railshooter','nr_rail'),('ds_side3d','side3d','nr_side3d'),('ds_life3d','life3d','nr_life3d'),('ds_maker2d','maker2d','nr_maker2d')]}
mini_dsg = ''.join(',%s:"%s"' % (k, base64.b64encode(v).decode()) for k, v in dsg.items())
c64rom = gzip.compress(open(f'{K}/engine/cruise64/nr_cruise64.z64','rb').read(),9)
bmrom = gzip.compress(open(f'{K}/engine/bmac64/n64/nr_bmac64.z64','rb').read(),9)
r64rom = gzip.compress(open(f'{K}/engine/richmond64/n64/nr_richmond64.z64','rb').read(),9)
sgrom = gzip.compress(open(f'{K}/engine/sigil/nr_sigil.nds','rb').read(),9)
w3rom = gzip.compress(open(f'{K}/engine/world3d/nr_world3d.nds','rb').read(),9)
w3n64 = gzip.compress(open(f'{K}/engine/w3soft/nr_w3soft_n64.z64','rb').read(),9)
w64rom = gzip.compress(open(f'{K}/engine/wrestling64/nr_wrestling64.z64','rb').read(),9)
w3psx = gzip.compress(open(f'{K}/engine/w3soft/nr_w3soft_psx.exe','rb').read(),9)
mon_gba = gz('ds/engine/monrpg/gba/nr_mon_gba.gba')
mon_nds = gz('ds/engine/monrpg/nds/nr_mon.nds')
mon_n64 = gz('ds/engine/monrpg/nr_mon_n64.z64')
w64psx = gzip.compress(open(f'{K}/engine/wrestling64/psx/notareal_wrestling_psx.exe','rb').read(),9)
fightrom = gzip.compress(open(f'{K}/engine/fight/nr_fight.nds', 'rb').read(), 9)
# The built ROMs live beside each mini port. The old `mini/dist` staging folder is not part of the
# repository, so reading it silently embedded an empty gzip for every small console (an export that
# looked successful but contained no engine). Read the real build outputs, and take the mode builds
# (race / RPG) from the same folders.
mini_gb = gz('mini/gb/nr_mini_gb.gb')
mini_nes = gz('mini/nes/nr_mini_nes.nes')
mini_gba = gz('mini/gba/nr_mini_gba.gba')
mini_n64 = gz('mini/n64/nr_mini_n64.z64')
mini_psx = gz('mini/psx/nr_mini_psx.exe')
mini_modes = {}
import glob
ROM_EXTS = {'.gb', '.gbc', '.nes', '.gba', '.z64', '.exe'}
for f in sorted(glob.glob(os.path.join(ROOT, 'mini/*/nr_mini_*_*.*'))):
    name, ext = os.path.splitext(os.path.basename(f))
    if ext.lower() not in ROM_EXTS or '_' not in name[len('nr_mini_'):]:
        continue
    nm = name[len('nr_'):]   # mini_race_gb
    mini_modes[nm] = gzip.compress(open(f, 'rb').read(), 9)
srom = gz('snes/side2d/nr_side2d.sfc')
sbk = gz('snes/basket/nr_basket.sfc')
skt = gz('snes/kart/nr_kart.sfc')
class _EmptyDB:
    row_factory = None
    def execute(self, q): return []
_dbpath = os.path.join(ROOT, 'out/rom_catalog.sqlite')
db = sqlite3.connect(_dbpath) if os.path.exists(_dbpath) else _EmptyDB()
db.row_factory = sqlite3.Row
tech = [dict(r) for r in db.execute('select system, category, game, platform, what, numbers, feel, use from systems')]
body = json.load(open(f'{K}/library/body_proportions.json'))
example = json.load(open(f'{K}/examples/lakewood_run.json'))
mini_extra = ''.join(f',{k}:"{base64.b64encode(v).decode()}"' for k, v in mini_modes.items())
import datetime
try:
    version = open(f'{K}/VERSION').read().strip() or 'unknown'
except OSError:
    version = 'unknown'
# A fingerprint of the sources the page is built from: every kit module (except the four that need node) and every
# editor script. The packaged copy in launcher/studio.html carries it and tests/test_build_stamp.js recomputes it
# from the sources, so a page left behind after a kit/editor change fails CI instead of shipping stale.
_nr_src = sorted(p for d in (f'{K}/kit', f'{K}/kit/vendor', f'{K}/editor') for p in (f'{d}/{f}' for f in os.listdir(d))
                 if p.endswith('.js') and p not in {f'{K}/kit/nremu.js', f'{K}/kit/nrscan.js', f'{K}/kit/nrselflearn.js', f'{K}/kit/nrworkspace.js'})
src_hash = hashlib.sha256(b''.join(open(p, 'rb').read() for p in _nr_src)).hexdigest()[:16]
data = (f'const NR_BUILD="{datetime.datetime.utcnow().strftime("%Y-%m-%d %H:%M")} UTC";\nconst NR_VERSION="{version}";\nconst NR_SRC_HASH="{src_hash}";\nconst LIB={json.dumps(lib)};\nconst ROMS={{ds_side2d:"{base64.b64encode(rom).decode()}",snes_side2d:"{base64.b64encode(srom).decode()}",snes_basket:"{base64.b64encode(sbk).decode()}",snes_kart:"{base64.b64encode(skt).decode()}",ds_puzzle:"{base64.b64encode(prom).decode()}",ds_fight:"{base64.b64encode(fightrom).decode()}",ds_arcade:"{base64.b64encode(arcrom).decode()}",ds_skate3d:"{base64.b64encode(skrom).decode()}",n64_skate3d:"{base64.b64encode(sk64rom).decode()}",ds_wrestling:"{base64.b64encode(wrrom).decode()}",n64_wrestling64:"{base64.b64encode(w64rom).decode()}",psx_wrestling64:"{base64.b64encode(w64psx).decode()}",n64_cruise64:"{base64.b64encode(c64rom).decode()}",n64_bmac64:"{base64.b64encode(bmrom).decode()}",n64_richmond64:"{base64.b64encode(r64rom).decode()}",gb_moonlight:"{base64.b64encode(mhrom).decode()}",ds_sigil:"{base64.b64encode(sgrom).decode()}",ds_bracelet:"{base64.b64encode(brrom).decode()}",ds_godsim:"{base64.b64encode(gsrom).decode()}",ds_moonlight:"{base64.b64encode(mlrom).decode()}"{mini_dsg},ds_world3d:"{base64.b64encode(w3rom).decode()}",n64_world3d:"{base64.b64encode(w3n64).decode()}",psx_world3d:"{base64.b64encode(w3psx).decode()}",mon_gba:"{base64.b64encode(mon_gba).decode()}",mon_nds:"{base64.b64encode(mon_nds).decode()}",mon_n64:"{base64.b64encode(mon_n64).decode()}",mini_gb:"{base64.b64encode(mini_gb).decode()}",mini_nes:"{base64.b64encode(mini_nes).decode()}",mini_gba:"{base64.b64encode(mini_gba).decode()}",mini_n64:"{base64.b64encode(mini_n64).decode()}",mini_psx:"{base64.b64encode(mini_psx).decode()}"{mini_extra}}};\nconst TECH={json.dumps(tech)};\nconst MH_DIALOG={mhdlg};\n'
        f'const BODY={json.dumps(body)};\nconst EXAMPLE={json.dumps(example)};')
logo = 'data:image/png;base64,' + base64.b64encode(open(os.path.join(ROOT, 'n64/nr_logo.png'), 'rb').read()).decode()
html = open(f'{K}/editor/editor.html').read()
kit = '\n'.join(open(f'{K}/kit/{m}').read() for m in ('nrkit.js', 'nr2dpowers.js', 'nrplatform.js', 'nrplatforms.js', 'nrverify.js', 'nrbmac.js', 'nrdisc.js', 'nrmusic.js', 'nrmidi.js', 'nrtouch.js', 'nrface.js', 'nrdecomp.js', 'nrgfx.js', 'nrlab.js', 'nrre.js', 'nrkarttrack.js', 'nrsnes.js', 'nrworld.js', 'nrmodes.js', 'nrpc.js', 'nrwrestling.js', 'nrwrestling64.js', 'nrcruise64.js', 'nrrichmond64.js', 'nrmoonlight.js', 'nrscope.js', 'nrdsgames.js', 'nrringtex.js', 'nraki.js', 'nrfight.js', 'nrpuzzle.js', 'nrmotion.js', 'nr3d.js', 'nrsprite3d.js', 'nranim.js', 'nrarcade.js', 'nrgradius.js',
 'nrfacade.js', 'nrdialog.js', 'nrhudlayout.js', 'nrpackfile.js', 'nrproject.js', 'nrvoxrig.js', 'nrmaker.js', 'nrplanread.js', 'nrroles.js', 'nrinspire.js', 'nrchecklist.js', 'nrmemory.js', 'nrwizard.js', 'nrlogic.js', 'nrautosave.js', 'nrimport.js', 'nrcloth.js', 'nrart.js', 'nr3d_sandbox.js', 'nrview.js', 'nrrace3d.js', 'nr3d_war.js', 'nrfacepng.js', 'nr3d_frontier.js', 'nr3d_frontier_play.js', 'nr3d_store.js', 'nr3d_rpg.js', 'nr3d_getaway.js', 'nr3d_frontier.js', 'nrdrive.js', 'nrpresets.js', 'nrkartparty.js', 'nrlife_data.js', 'nrlifeedit.js', 'nrgems.js', 'nrcolor.js', 'nrpacks.js', 'nrroom.js', 'nrlife.js', 'nrlife_ui.js', 'nralife.js', 'nralife_ui.js', 'nr3dpresets.js', 'nrphys.js', 'nrrecipes.js', 'nrscans.js', 'nrtex.js', 'nrartstyle.js', 'nrfaces.js', 'nrtimeline.js', 'nrcutscene.js', 'nrconsole.js', 'nrsigil_data.js', 'nrsigil.js', 'nrsixthseal.js', 'nrnorthmemphis.js', 'nrbracelet.js', 'nrgodsim.js', 'nrberea.js', 'nrtes.js', 'nrworld3d.js', 'nrrhodesia.js', 'nrrhodesia_art.js', 'nrlimits.js', 'nrcaps.js', 'nrbuilder.js', 'nrtemplates.js', 'nrshell.js', 'nrgame.js', 'nrrun.js', 'nrplaymenu.js', 'nrplan.js', 'nrenginekit.js', 'nrbuild.js', 'nrtools.js', 'nrjoy.js', 'nrweb.js', 'nrromlib.js', 'nrpaint.js', 'nrtilebrowse.js', 'nrplayertools.js', 'nrcreativetools.js', 'nrdevtools.js', 'nrkitai.js', 'nrcapabilities.js', 'nrfixes.js', 'nrmatrix.js', 'nrtasks.js', 'nrai.js', 'nrknowledge.js', 'nrjoyeval.js', 'nritemaudit.js', 'nrfit.js', 'nrassets.js', 'nrbalance.js', 'nrmini.js', 'nrmon_data.js', 'nrmon.js', 'nrmon_care.js', 'nrmon_battle.js', 'nrmon_art.js', 'nrmon_pc.js', 'nrmon_dex.js', 'nrmon_weather.js', 'nrmon_world.js', 'nrmon_tm.js', 'nrmon_romance.js', 'nrcell.js', 'nrspore.js', 'nrside2d.js', 'nrengines.js', 'vendor/pico_mod.js', 'vendor/facefinder.js'))
# The kit list above is every module the studio page runs. Modules that need node (fs, child processes, the
# filesystem) stay out on purpose: nremu.js, nrscan.js, nrselflearn.js and nrworkspace.js are for the desktop
# program and the command line, and nrengines.js is bundled under the name NREngineIndex because the Engines tab
# already owns the global NREngines for its engine packs and overrides.
genres = json.load(open(f'{K}/presets/genres.json'))
catalog = [dict(r) for r in db.execute('select game, platform, genre from games order by platform, game')]
data += 'const KITSRC=' + json.dumps({'nrworld': open(f'{K}/kit/nrworld.js').read(), 'nr2dpowers': open(f'{K}/kit/nr2dpowers.js').read(), 'nrmusic': open(f'{K}/kit/nrmusic.js').read(), 'nrfight': open(f'{K}/kit/nrwrestling.js').read() + '\n;\n' + open(f'{K}/kit/nrwrestling64.js').read() + '\n;\n' + open(f'{K}/kit/nrfight.js').read(), 'nr3d': open(f'{K}/kit/nr3d.js').read(), 'nranim': open(f'{K}/kit/nranim.js').read(), 'nrwrestling64': open(f'{K}/kit/nrwrestling64.js').read(), 'nraki': open(f'{K}/kit/nrringtex.js').read() + '\n;\n' + open(f'{K}/kit/nraki.js').read(), 'nrpuzzle': open(f'{K}/kit/nrpuzzle.js').read(), 'nrtimeline': open(f'{K}/kit/nrtimeline.js').read(), 'nrcutscene': open(f'{K}/kit/nrcutscene.js').read(), 'nrplaymenu': open(f'{K}/kit/nrplaymenu.js').read(), 'nrarcade': ''.join(open(f'{K}/kit/{m}.js').read() + '\n;\n' for m in ('nrmotion', 'nr3d', 'nrsprite3d', 'nranim', 'nrfacade', 'nrcloth', 'nrarcade', 'nrgradius', 'nr3d_sandbox', 'nr3d_war', 'nr3d_store', 'nrberea', 'nr3d_rpg', 'nr3d_frontier', 'nrdrive', 'nrpresets', 'nrkartparty', 'nrlife_data', 'nrgems', 'nrcolor', 'nrroom', 'nrlife', 'nrlife_ui', 'nralife', 'nralife_ui', 'nr3d_getaway'))}).replace('</', '<\\/') + ';\n'
data += '\nconst ABOUT_TEXT=' + json.dumps(open(f'{K}/editor/about.txt').read()) + ';'
data += '\nconst TES_REF=' + open(f'{K}/presets/tes_reference.json').read() + ';'
data += '\nconst MEASURED=' + open(f'{K}/presets/measured.json').read() + ';'
# The internal AI's design primer and work record. They are plain data so the browser, node tests and the
# desktop model all read the same text; nrknowledge.js prefers these globals in the browser.
_plan_dir = os.path.join(os.path.dirname(K), 'docs')
try:
    data += '\nconst NR_PLAN=' + json.dumps({'tasks': json.load(open(os.path.join(_plan_dir, 'plan', 'tasks.json'))), 'log': open(os.path.join(_plan_dir, 'SESSION_LOG.md')).read()[:12000]}) + ';'   # Joy reads the shared plan offline (WP-4.7)
except OSError:
    data += '\nconst NR_PLAN=null;'
data += '\nconst GAME_KNOWLEDGE=' + open(f'{K}/presets/game_knowledge.json').read() + ';'
data += '\nconst STUDIO_WORKLOG=' + open(f'{K}/presets/studio_worklog.json').read() + ';'
_ld=lambda f: json.load(open(f'{K}/{f}'))
_rows=lambda q: [dict(r) for r in db.execute(q)]
REFS={'design_refs':_ld('presets/design_refs.json'),'progression':_ld('presets/progression.json'),'gta':_ld('presets/gta_tables.json'),'motion':_ld('library/measured_motion.json'),'body':_ld('library/body_proportions.json'),
 'systems':_rows('select system,category,game,platform,routine,what,numbers,feel,use from systems'),
 'tech':_rows('select game,platform,area,item,value from tech_fingerprints'),
 'my_games':_ld('presets/my_games.json'),'rom_sources':_ld('presets/rom_sources.json'),'story_api':_rows('select game,command,scripts from story_api order by scripts desc limit 80')}
data += '\nconst REFS=' + json.dumps(REFS) + ';'
data += f'\nconst GENRES={json.dumps(genres)};\nconst CATALOG={json.dumps(catalog)};'
if os.path.exists(f'{K}/library/code_db.json'): data += f'\nconst CODEDB={open(f"{K}/library/code_db.json").read()};'
else: data += '\nconst CODEDB=[];'
html = html.replace('__LOGO__', logo).replace('__DATA__', data).replace('__NRKIT__', lambda_kit := kit).replace('__EDITOR__', open(f'{K}/editor/editor.js').read() + '\n' + open(f'{K}/editor/editor_plus.js').read() + '\n' + open(f'{K}/editor/editor_world.js').read() + '\n' + open(f'{K}/editor/editor_gfx.js').read() + '\n' + open(f'{K}/editor/editor_fight.js').read() + '\n' + open(f'{K}/editor/editor_moonlight.js').read() + '\n' + open(f'{K}/editor/editor_dsgame.js').read() + '\n' + open(f'{K}/editor/editor_cruise.js').read() + '\n' + open(f'{K}/editor/editor_bmac.js').read() + '\n' + open(f'{K}/editor/editor_richmond.js').read() + '\n' + open(f'{K}/editor/editor_puzzle.js').read() + '\n' + open(f'{K}/editor/editor_re.js').read() + '\n' + open(f'{K}/editor/editor_templates.js').read() + '\n' + open(f'{K}/editor/editor_fit.js').read() + '\n' + open(f'{K}/editor/editor_story.js').read() + '\n' + open(f'{K}/editor/editor_timeline.js').read() + '\n' + open(f'{K}/editor/editor_logic.js').read() + '\n' + open(f'{K}/editor/editor_scenes.js').read() + '\n' + open(f'{K}/editor/emu.js').read() + '\n' + open(f'{K}/editor/editor_color.js').read() + '\n' + open(f'{K}/editor/editor_recipes.js').read() + '\n' + open(f'{K}/editor/editor_sigil.js').read() + '\n' + open(f'{K}/editor/editor_berea.js').read() + '\n' + open(f'{K}/editor/editor_bracelet.js').read() + '\n' + open(f'{K}/editor/editor_games3d.js').read() + '\n' + open(f'{K}/editor/editor_sprite3d.js').read() + '\n' + open(f'{K}/editor/editor_rig.js').read() + '\n' + open(f'{K}/editor/editor_maker.js').read() + '\n' + open(f'{K}/editor/editor_checklist.js').read() + '\n' + open(f'{K}/editor/editor_wizard.js').read() + '\n' + open(f'{K}/editor/editor_godsim.js').read() + '\n' + open(f'{K}/editor/editor_getaway.js').read() + '\n' + open(f'{K}/editor/editor_rhodesia.js').read() + '\n' + open(f'{K}/editor/editor_spore.js').read() + '\n' + open(f'{K}/editor/editor_frontier.js').read() + '\n' + open(f'{K}/editor/editor_engines.js').read() + '\n' + open(f'{K}/editor/editor_build.js').read() + '\n' + open(f'{K}/editor/editor_assets.js').read() + '\n' + open(f'{K}/editor/editor_paint.js').read() + '\n' + open(f'{K}/editor/editor_emu.js').read() + '\n' + open(f'{K}/editor/editor_mon.js').read() + '\n' + open(f'{K}/editor/editor_kit.js').read() + '\n' + open(f'{K}/editor/editor_cast.js').read() + '\n' + open(f'{K}/editor/editor_mhgb.js').read() + '\n' + open(f'{K}/editor/editor_level3d.js').read() + '\n' + open(f'{K}/editor/editor_faces.js').read() + '\n' + open(f'{K}/editor/editor_preview.js').read() + '\n' + open(f'{K}/editor/editor_play.js').read() + '\n' + open(f'{K}/editor/editor_skatepark.js').read() + '\n' + open(f'{K}/editor/editor_skatelevels.js').read() + '\n' + open(f'{K}/editor/editor_store.js').read() + '\n' + open(f'{K}/editor/editor_designs.js').read() + '\n' + open(f'{K}/editor/editor_presets.js').read() + '\n' + open(f'{K}/editor/editor_identity.js').read() + '\n' + open(f'{K}/editor/editor_aidock.js').read())
os.makedirs(f'{K}/dist', exist_ok=True)
open(os.path.join(K, 'dist/notareal_studio.html'), 'w').write(html)
print('editor built', len(html) // 1024, 'KB; rom gz', len(rom) // 1024, 'KB; tech rows', len(tech))
