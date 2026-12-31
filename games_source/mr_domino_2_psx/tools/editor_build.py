#!/usr/bin/env python3
"""One-click build for the Mr. Domino 2 stage editor (audit item C6: export -> build).

Workflow:
  1. In the editor (editor/index.html) press "Export + Build".  It validates every stage the editor holds and
     downloads one bundle file, domino2_build.json ({"stages": [ ...stage JSON objects... ]}).
  2. Run, from games_source/mr_domino_2_psx:
         python3 tools/editor_build.py ~/Downloads/domino2_build.json
     The script runs the whole pipeline and stops at the first failure:
         a. write each stage to stages/stageNN.json (a file is only touched when its content changed)
         b. regenerate the art of the changed stages:  python3 tools/gen_stage_art.py --only N   (skip: --no-art)
         c. regenerate the track tables:               python3 tools/make_track.py, then make_track.py --check
         d. regenerate the C stage tables:             python3 tools/stage_data.py
         e. refresh the editor's bundled stage data:   python3 tools/make_editor_data.py
         f. build the game and the disc image:         cmake --build <build dir> -j 4
            (--no-iso builds only the mrdom2 target; --no-build skips this step)
     The build directory is --build-dir, or $DOMINO_BUILD_DIR, /tmp/d2build or ./build, whichever has a
     CMakeCache.txt.  When none is configured the build step is skipped with a clear message (not an error).

Options:
  --no-art        do not regenerate the stage art (fast: only the C tables and the disc change)
  --no-iso        build only the game executable target (mrdom2), not the CD image
  --no-build      stop after the data steps
  --build-dir DIR use this CMake build directory
  --serve         after the build, serve the editor at http://localhost:8765/ (Ctrl+C stops it); with no
                  bundle, --serve just serves the editor

Exit status: 0 only when every step passed (or the build step was cleanly skipped because no CMake build
directory is configured); otherwise 1, and the last line says EDITOR BUILD FAILED.

The commit history notes the split so far: this script replaces the manual make_track / stage_data /
make_editor_data / cmake --build chain for editor changes; it does not touch tools/export_assets.py."""
import functools, http.server, json, os, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)                       # games_source/mr_domino_2_psx
STAGES_DIR = os.path.join(ROOT, "stages")
EDITOR_DIR = os.path.join(ROOT, "editor")
SERVE_PORT = 8765


class BuildError(Exception):
    pass


def strip_private(o):
    """drop editor-only keys (leading underscore) everywhere in the stage object"""
    if isinstance(o, dict):
        return {k: strip_private(v) for k, v in o.items() if not k.startswith("_")}
    if isinstance(o, list):
        return [strip_private(v) for v in o]
    return o


def load_bundle(path):
    try:
        data = json.load(open(path, encoding="utf-8"))
    except Exception as e:
        raise BuildError("cannot read bundle %s: %s" % (path, e))
    if isinstance(data, dict) and isinstance(data.get("stages"), list):
        stages = data["stages"]
    elif isinstance(data, dict) and "id" in data:
        stages = [data]
    elif isinstance(data, list):
        stages = data
    else:
        raise BuildError("bundle must be a domino2_build.json ({stages: [...]}), a stage list or one stage object")
    if not stages:
        raise BuildError("bundle lists no stages")
    out = []
    for i, st in enumerate(stages):
        if not isinstance(st, dict):
            raise BuildError("stage %d in the bundle is not an object" % (i + 1))
        st = strip_private(st)
        if not isinstance(st.get("id"), int) or isinstance(st.get("id"), bool) or st["id"] < 1:
            raise BuildError("stage %d in the bundle has no positive integer id" % (i + 1))
        out.append(st)
    out.sort(key=lambda s: s["id"])
    ids = [s["id"] for s in out]
    if ids != list(range(1, len(ids) + 1)):
        raise BuildError("stage ids must be 1..%d in order (found %s); stage_data.py reads stages/stage01..NN.json" % (len(ids), ids))
    return out


def write_stages(stages):
    """write each stage to stages/stageNN.json; return the list of ids whose file content changed"""
    os.makedirs(STAGES_DIR, exist_ok=True)
    changed = []
    for st in stages:
        path = os.path.join(STAGES_DIR, "stage%02d.json" % st["id"])
        old = None
        if os.path.exists(path):
            try:
                old = json.load(open(path, encoding="utf-8"))
            except Exception:
                old = None
        if old == st:
            print("  stage %02d: unchanged (%s)" % (st["id"], os.path.basename(path)))
            continue
        with open(path, "w", encoding="utf-8") as f:
            json.dump(st, f, indent=2)
            f.write("\n")
        changed.append(st["id"])
        print("  stage %02d: written (%s, %d bytes)" % (st["id"], os.path.basename(path), os.path.getsize(path)))
    return changed


def run(cmd, label):
    print("$ " + " ".join(cmd), flush=True)
    r = subprocess.run(cmd, cwd=ROOT)
    if r.returncode != 0:
        raise BuildError("%s failed (exit %d): %s" % (label, r.returncode, " ".join(cmd)))


def find_build_dir(arg):
    tried = []
    if arg:
        tried = [os.path.abspath(arg)]
    else:
        env = os.environ.get("DOMINO_BUILD_DIR")
        if env:
            tried.append(os.path.abspath(env))
        tried += ["/tmp/d2build", os.path.join(ROOT, "build")]
    for c in tried:
        if os.path.exists(os.path.join(c, "CMakeCache.txt")):
            return c, tried
    return None, tried


def serve_editor():
    handler = functools.partial(http.server.SimpleHTTPRequestHandler, directory=EDITOR_DIR)
    http.server.ThreadingHTTPServer.allow_reuse_address = True
    srv = http.server.ThreadingHTTPServer(("127.0.0.1", SERVE_PORT), handler)
    print("editor served at http://localhost:%d/  (Ctrl+C stops it)" % SERVE_PORT, flush=True)
    try:
        srv.serve_forever()
    except KeyboardInterrupt:
        print("editor server stopped")


def main(argv):
    args = argv[1:]
    bundle = None
    no_art = no_iso = no_build = serve = False
    build_dir_arg = None
    i = 0
    while i < len(args):
        a = args[i]
        if a == "--no-art":
            no_art = True; i += 1
        elif a == "--no-iso":
            no_iso = True; i += 1
        elif a == "--no-build":
            no_build = True; i += 1
        elif a == "--serve":
            serve = True; i += 1
        elif a == "--build-dir":
            if i + 1 >= len(args):
                raise BuildError("--build-dir needs a directory")
            build_dir_arg = args[i + 1]; i += 2
        elif a in ("-h", "--help"):
            print(__doc__)
            return 0
        elif a.startswith("-"):
            raise BuildError("unknown option: " + a)
        elif bundle is None:
            bundle = a; i += 1
        else:
            raise BuildError("only one bundle file can be given")
    if bundle is None:
        if serve:
            serve_editor()
            return 0
        print(__doc__)
        return 2

    step = "load bundle"
    try:
        print("Mr. Domino 2 editor build: " + bundle)
        stages = load_bundle(bundle)
        print("  bundle holds %d stage(s): %s" % (len(stages), ", ".join(s.get("title", "?") for s in stages)))
        step = "write stage JSON"
        changed = write_stages(stages)
        if changed and not no_art:
            step = "stage art"
            for n in changed:
                run([sys.executable, "tools/gen_stage_art.py", "--only", str(n)], "gen_stage_art.py --only %d" % n)
                # gen_stage_art rewrites the stage's assets/props/scenery/icon fields in its JSON
                run([sys.executable, "tools/make_track.py"], "make_track.py (after art)")
        elif changed:
            print("  art skipped (--no-art): the changed stages keep their current art")
        step = "track tables"
        run([sys.executable, "tools/make_track.py"], "make_track.py")
        run([sys.executable, "tools/make_track.py", "--check"], "make_track.py --check")
        step = "stage tables"
        run([sys.executable, "tools/stage_data.py"], "stage_data.py")
        step = "editor data"
        run([sys.executable, "tools/make_editor_data.py"], "make_editor_data.py")

        if no_build:
            print("  cmake build skipped (--no-build)")
        else:
            step = "cmake build"
            bdir, tried = find_build_dir(build_dir_arg)
            if bdir is None:
                print("  SKIP cmake build: no configured CMake build directory (looked in: %s)." % ", ".join(tried))
                print("  Configure it once (see README, PSn00bSDK 0.24): cmake -S . -B /tmp/d2build -DCMAKE_TOOLCHAIN_FILE=...")
                print("  then run this script again.")
            else:
                cmd = ["cmake", "--build", bdir, "-j", "4"]
                if no_iso:
                    cmd += ["--target", "mrdom2"]
                run(cmd, "cmake --build " + bdir)
                for f in ("mr_domino_2.bin", "mr_domino_2.cue"):
                    p = os.path.join(bdir, f)
                    if os.path.exists(p):
                        print("  built %s (%d bytes)" % (f, os.path.getsize(p)))
                    elif f == "mr_domino_2.cue" and no_iso:
                        pass
                    else:
                        print("  note: %s not found in %s" % (f, bdir))
        print("EDITOR BUILD OK (%d stage(s), %d changed%s%s)" % (
            len(stages), len(changed), ", art skipped" if (changed and no_art) else "",
            ", build skipped" if no_build else ""))
        if serve:
            serve_editor()
        return 0
    except BuildError as e:
        print("EDITOR BUILD FAILED at step '%s': %s" % (step, e))
        return 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
