#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Make the installer site (GitHub Pages) for the FM1 Orchestral Engine.

The installer is HAWK CHUA's (web/index_pkg.html with fm1pkg.js, fm1ota.js and
fm1backup.js: the FM-1 is written over Web MIDI, in Chrome or Edge, nothing
to install), taken from a pinned HAWK checkout and given this firmware's
name and words. The page itself checks the package: the FM-1 identity
(FM-1_NNN) and Felucca's own loader in it, as HAWK's make_site.py does.

  python3 tools/make_site.py HAWK_DIR VERSION OUT_DIR STABLE.fwsc [BLE.fwsc]

  OUT/index.html                      choose: the stable package or the -ble one
  OUT/webapp/installer/               the stable package's installer
  OUT/webapp/installer-ble/           the Bluetooth MIDI package's installer
  OUT/firmware/fm1-orchestral-*.fwsc  the packages, LICENSE, LICENSING.md, LICENSES/
  OUT/webapp/try/ + OUT/build/emu/    the browser build, if build/emu/orch.wasm exists

SOURCE_URL (environment) is linked from the installer.
"""
import json
import os
import re
import shutil
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BLOCKS, BLK, KEEP = 20, 0x30, 0x2F
NAME = "FM1 Orchestral Engine"


def strip_module(src):
    src = re.sub(r"^export\s+", "", src, flags=re.M)
    return re.sub(r"^import .*?;\n", "", src, flags=re.M)


def product_of(raw):
    """the package identity: one marker byte after each of the first 20 blocks (fm1pkg.js productOf)"""
    return "".join(chr((m - i - 1) & 0xFF) for i in range(BLOCKS) if (m := raw[i * BLK + KEEP]) != 0x7D)


def check(raw, pkg):
    product = product_of(raw)
    if not re.fullmatch(r"FM-1_\d{3}", product):
        raise SystemExit(f"{pkg}: identity {product!r} is not an FM-1 package (FM-1_NNN)")
    if b"FELUCCA-LOADER-1" not in raw:
        raise SystemExit(f"{pkg}: no Felucca loader in it; only fm1pkg_make.py packages are published")
    return product


def words(kb, ble):
    """the page's own words: (old, new) pairs, each old string must be found"""
    what_nl = (f"het orkest is een compleet pakket van ~{kb} KB (30 instrumenten als fysieke modellen, "
               "de scènes en presets, plus een eigen update-loader)")
    what_en = (f"the orchestra is a complete ~{kb} KB package (30 physically modelled instruments, "
               "the scenes and presets, plus its own update loader)")
    extra_nl = (" Deze versie heeft Bluetooth MIDI (experimenteel): de radio staat uit bij het opstarten, "
                "zet hem aan op de CONSOLE-pagina, PRESETS draaien naar de BLE-bank.") if ble else ""
    extra_en = (" This version has Bluetooth MIDI (experimental): the radio is off at boot; switch it on "
                "on the CONSOLE page, turn PRESETS to the BLE bank.") if ble else ""
    title = NAME + (" · Bluetooth MIDI" if ble else "")
    return [
        ("<title>HAWK CHUA installer</title>", f"<title>{title} installer</title>"),
        ("<h1>HAWK CHUA</h1>", f"<h1>{title}</h1>"),
        ('intro: "Zet HAWK CHUA op je M-VAVE FM-1, rechtstreeks vanuit de browser."',
         f'intro: "Zet de {NAME} op je M-VAVE FM-1, rechtstreeks vanuit de browser. '
         f'Het is een beta die nog niet op een FM-1 is getest.{extra_nl}"'),
        ('intro: "Put HAWK CHUA on your M-VAVE FM-1, straight from the browser."',
         f'intro: "Put the {NAME} on your M-VAVE FM-1, straight from the browser. '
         f'It is a beta, not yet tested on an FM-1.{extra_en}"'),
        ("HAWK CHUA is een compleet pakket van ~600 KB (de synth, 512 presets, de lettertypes en tabellen, "
         "plus een eigen update-loader)", what_nl),
        ("HAWK CHUA is a complete ~600 KB package (the synth, 512 presets, the fonts and tables, "
         "plus its own update loader)", what_en),
        ('ownTitle: "Een HAWK CHUA-bestand van jezelf (beta)"', 'ownTitle: "Een eigen orkest-bestand (beta)"'),
        ('ownTitle: "A HAWK CHUA file of your own (beta)"', 'ownTitle: "An orchestra file of your own (beta)"'),
        ('ownFile: "HAWK CHUA .fwsc"', 'ownFile: "FM1 Orchestral .fwsc"', 2),
        ('ownBad: "Geen HAWK CHUA-bestand (Felucca) voor de FM-1."',
         'ownBad: "Geen Felucca-bestand voor de FM-1."'),
        ('ownBad: "Not a HAWK CHUA (Felucca) file for the FM-1."', 'ownBad: "Not a Felucca file for the FM-1."'),
        ('explain: "Hoe HAWK CHUA werkt (interactief)"', 'explain: "Wat er nieuw is"'),
        ('explain: "How HAWK CHUA works (interactive)"', 'explain: "What is new"'),
        ('manual: "Handleiding (PDF)"', 'manual: "Het paneel"'),
        ('manual: "Manual (PDF, Dutch)"', 'manual: "The panel"'),
        ('done: "Klaar. HAWK CHUA staat op je FM-1."', f'done: "Klaar. De {NAME} staat op je FM-1."'),
        ('done: "Done. HAWK CHUA is on your FM-1."', f'done: "Done. The {NAME} is on your FM-1."'),
        ('sayK("ready", "HAWK CHUA " + meta.version);', f'sayK("ready", "{NAME} " + meta.version);'),
        ("HAWK CHUA: a synthesizer whose oscillator is Chua's circuit. Built on Felucca by Leo Kuroshita (@kurogedelic),",
         f"{NAME}: an orchestra of physical models for the FM-1, by Plieuw, on the HAWK CHUA runtime"
         + (" (its experimental Bluetooth MIDI branch)" if ble else "")
         + ". HAWK CHUA and its installer are built on Felucca by Leo Kuroshita (@kurogedelic),"),
        ('<a href="../../chua.html" data-t="explain"></a> · <a href="../../HAWK-CHUA-handleiding.pdf" data-t="manual"></a>',
         '<a href="https://github.com/Plieuw/fm1orkestpm/blob/beta/0.6.0-refine/docs/CHANGES_0.6.0.md" '
         'target="_blank" rel="noopener" data-t="explain"></a> · '
         '<a href="https://github.com/Plieuw/fm1orkestpm/blob/beta/0.6.0-refine/docs/PANEL.md" '
         'target="_blank" rel="noopener" data-t="manual"></a>'),
    ]


def page(hawk, meta, kb, ble):
    html = (hawk / "web" / "index_pkg.html").read_text(encoding="utf-8")
    for w in words(kb, ble):
        old, new, n = (w + (1,))[:3]
        if html.count(old) != n:
            raise SystemExit(f"index_pkg.html: {old[:50]!r} found {html.count(old)} times, not {n}; "
                             "update tools/make_site.py for this HAWK revision")
        html = html.replace(old, new)
    lib = "\n".join(strip_module((hawk / "web" / f).read_text(encoding="utf-8"))
                    for f in ("fm1pkg.js", "fm1ota.js", "fm1backup.js"))
    for mark in ("/*LIB*/", "/*META*/"):
        if html.count(mark) != 1:
            raise SystemExit(f"index_pkg.html must contain {mark} once")
    return html.replace("/*LIB*/", lib).replace("/*META*/", json.dumps(meta))


def main(hawk, version, out, stable, ble=None):
    hawk, out = Path(hawk), Path(out)
    fw = out / "firmware"
    fw.mkdir(parents=True, exist_ok=True)
    for old in fw.glob("fm1-orchestral-*.fwsc"):
        old.unlink()
    safe = re.sub(r"[^A-Za-z0-9.-]", "-", version)
    made = []
    for pkg, suffix in ((stable, ""), (ble, "-ble")):
        if not pkg:
            continue
        raw = Path(pkg).read_bytes()
        product = check(raw, pkg)
        name = f"fm1-orchestral-{safe}{suffix}.fwsc"
        shutil.copy(pkg, fw / name)
        meta = {"version": version + suffix, "product": product, "pkg": "../../firmware/" + name,
                "source": os.environ.get("SOURCE_URL", "")}
        inst = out / "webapp" / f"installer{suffix}"
        inst.mkdir(parents=True, exist_ok=True)
        (inst / "index.html").write_text(page(hawk, meta, (len(raw) + 1023) // 1024, bool(suffix)),
                                         encoding="utf-8")
        made.append((suffix, name, len(raw), product))

    lic = hawk / "LICENSES"                          # the package holds JieLi SDK files (Apache-2.0)
    (fw / "LICENSES").mkdir(exist_ok=True)
    names = sorted(f.name for f in lic.glob("*.txt"))
    for n in names:
        shutil.copy(lic / n, fw / "LICENSES" / n)
    (fw / "LICENSES" / "index.html").write_text(
        '<!doctype html><meta charset="utf-8"><title>Licences</title><h1>Licence texts</h1><ul>'
        + "".join(f'<li><a href="{n}">{n}</a></li>' for n in names)
        + '</ul><p><a href="../LICENSING.md">LICENSING.md</a> · <a href="../LICENSE">LICENSE (GPL-3.0)</a></p>\n',
        encoding="utf-8")
    for doc in ("LICENSE", "LICENSING.md"):
        shutil.copy(hawk / doc, fw / doc)

    wasm = ROOT / "build" / "emu" / "orch.wasm"     # the browser build (web/emu/build.sh)
    if wasm.exists():
        emu = out / "webapp" / "try"
        shutil.copytree(ROOT / "web" / "emu", emu, dirs_exist_ok=True,
                        ignore=shutil.ignore_patterns("*.c", "*.sh", "*.mjs", "include"))
        # ui.js fetches ../../build/emu/orch.wasm, as in the repository
        (out / "build" / "emu").mkdir(parents=True, exist_ok=True)
        shutil.copy(wasm, out / "build" / "emu" / "orch.wasm")

    rows = "".join(
        f'<li><a href="webapp/installer{s}/"><b>{"Bluetooth MIDI (experimenteel)" if s else "Standaard"}</b></a>'
        f' · {n} ({size // 1024} KB) · <a href="firmware/{n}" download>.fwsc</a></li>'
        for s, n, size, _ in made)
    try_link = ' · <a href="webapp/try/">Speel in de browser</a>' if wasm.exists() else ""
    (out / "index.html").write_text(f"""<!doctype html>
<html lang="nl"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>{NAME} {version}</title>
<style>body{{font:16px/1.5 system-ui,sans-serif;max-width:40rem;margin:2rem auto;padding:0 1rem;
background:#1d1715;color:#efe6dc}}a{{color:#e7a95b}}h1{{color:#f3d9b8;font-weight:600}}
li{{margin:.6rem 0}}.small{{font-size:.85rem;opacity:.8}}</style>
<h1>{NAME}</h1>
<p>versie / version {version}. Kies een pakket; de installatie gaat via Web MIDI in Chrome of Edge.</p>
<ul>{rows}</ul>
<p class="small">Een beta, niet op een FM-1 getest. Herstel: OCT- en OCT+ 5 s vasthouden bij het aanzetten (UBOOT).
Eigen risico, geen garantie (GPL-3.0).{try_link} ·
<a href="https://github.com/Plieuw/fm1orkestpm">bron / source</a></p>
</html>
""", encoding="utf-8")
    for s, n, size, product in made:
        print(f"site: webapp/installer{s}/ -> firmware/{n} ({size} B, {product})")


if __name__ == "__main__":
    if len(sys.argv) not in (5, 6):
        sys.exit(__doc__)
    main(*sys.argv[1:])
