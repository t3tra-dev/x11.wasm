"""Build selected upstream XTS test purposes against libx11wasm.a."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

from xts_intrinsics_children import xt_program_files
from xts_intrinsics_inputs import correct_xt_source

ROOT = Path(__file__).resolve().parents[1]
HARNESS = ROOT / "test/xts-direct"
XT_CHAPTERS = tuple(f"Xt{n}" for n in range(3, 16)) + ("XtC", "XtE")


def run(args, **kwargs):
    subprocess.run([str(arg) for arg in args], check=True, **kwargs)


def corrected_input(source, out, patch=None):
    """Apply the pinned XTS input erratum to a build-local copy."""
    corrected = out / source.name
    if patch is None:
        patch = ROOT / "tools/xts-inputs" / (source.name + ".patch")
    run(["patch", "-s", "-F", "0", "-o", corrected, source, patch])
    return corrected


def read_plan(manifests):
    plan = []
    seen = set()
    for manifest in manifests:
        for line in manifest.read_text().splitlines():
            words = line.partition("#")[0].split()
            if not words:
                continue
            name = words[0]
            verdicts = {}
            verdict = "PASS"
            for index, word in enumerate(words[1:], 1):
                if word in ("FAIL:", "NOTINUSE:", "UNSUPPORTED:", "UNTESTED:"):
                    if index + 1 == len(words) or not words[index + 1].isdecimal():
                        raise ValueError(f"{manifest}: missing purpose after {word} in {line}")
                    verdict = word[:-1]
                    continue
                if not word.isdecimal() or int(word) < 1 or int(word) in verdicts:
                    raise ValueError(f"{manifest}: invalid or duplicate purpose {word} in {line}")
                verdicts[int(word)] = verdict
            if (not re.fullmatch(r"(?:Xlib\d+|Xopen|Xproto|XI(?:proto)?|SHAPE|Xt(?:\d+|[CE]))/\w+", name) or name in seen
                    or not verdicts):
                raise ValueError(f"{manifest}: invalid or duplicate entry {line}")
            seen.add(name)
            entry = dict(name=name, purposes=sorted(verdicts), category=manifest.stem,
                         script=name.replace("/", "-") + ".js")
            expected = {tp: value for tp, value in verdicts.items() if value != "PASS"}
            if expected:
                entry["expectedVerdicts"] = expected
            plan.append(entry)
    if not plan:
        raise ValueError("No XTS cases selected")
    return plan


def build_mc(xts, out):
    source_dir = xts / "xts5/src/bin/mc"
    sources = sorted(source_dir.glob("*.c"))
    # The pinned mc normally skips parsing unselected assertions. Process all
    # parser and codegen state, but emit definitions and TET entries only for -a.
    with TemporaryDirectory(dir=out) as temp:
        for name in ("main.c", "sections.c", "code.c"):
            original = source_dir / name
            local = Path(temp) / name
            shutil.copyfile(original, local)
            sources[sources.index(original)] = local
        run(["patch", "-p1", "-s", "-i", ROOT / "tools/xts-mc-selection.patch"], cwd=temp)
        mc = out / "mc"
        run([os.environ.get("HOST_CC", "cc"), "-std=gnu11", "-w", f'-DBUILD_TET_ROOT="{xts}"',
             "-I", source_dir, *sources, "-o", mc])
    return mc


def verify_selected_bodies(name, selected, program, complete):
    """Selected test functions must match the bodies emitted without mc -a."""
    tests, marker, _ = program.partition("/* End of Test Cases */")
    if not marker:
        raise ValueError(f"{name}: missing end of XTS test cases")
    parts = re.split(r"(?m)^static void t(\d+)\(void\)\{", tests)
    if sorted(map(int, parts[1::2])) != sorted(selected):
        raise ValueError(f"{name}: missing or unexpected generated XTS test functions")
    for number, section in zip(parts[1::2], parts[2::2]):
        # mc puts optional include-boundary comments between complete functions.
        body, end, _ = section.rpartition("\n}")
        if not end or f"static void t{number}(void){{{body}{end}" not in complete:
            raise ValueError(f"{name} TP {int(number)}: mc -a changed the test body")


def generated_purposes(program):
    return list(map(int, re.findall(r"\{\s*t\d+\s*,\s*(\d+)\s*\}", program)))


def full_suite_plan(mc, upstream, groups, out):
    """Generate every original purpose for an exploratory coverage run."""
    plan = []
    with TemporaryDirectory(dir=out) as temp:
        generated = Path(temp) / "complete.c"
        for group in groups:
            for source in sorted((upstream / group).rglob("*.m")):
                run([mc, "-o", generated, source], cwd=temp)
                plan.append(dict(name=f"{group}/{source.stem}", category=group.lower(),
                                 purposes=generated_purposes(generated.read_text()),
                                 script=f"{group}-{source.stem}.js"))
    return plan


def base_program(name):
    if name.startswith("Xproto/"):
        return name.removesuffix("_r5")
    return name.removesuffix("_m")


def write_inventory(mc, upstream, plan, out, *, all_chapters):
    """Count unique upstream purposes. Function and macro variants may share a purpose."""
    selection = {}
    for entry in plan:
        name = entry["name"]
        variants = selection.setdefault(base_program(name), {})
        variants[name] = entry["purposes"]
    groups = {name.split("/")[0] for name in selection}
    if all_chapters:
        # These upstream suites need extensions or Xt Intrinsics. Keep their
        # untouched purposes visible in the inventory of a full run.
        groups.update(p.name for p in upstream.iterdir()
                      if p.is_dir() and re.fullmatch(r"XI(?:proto)?|SHAPE|Xt(?:[0-9]+|[CE])", p.name))
    inventory = {}
    with TemporaryDirectory(dir=out) as temp:
        generated = Path(temp) / "inventory.c"
        for group in sorted(groups):
            programs = {}
            for source in sorted((upstream / group).rglob("*.m")):
                name = group + "/" + source.stem
                run([mc, "-o", generated, source], cwd=temp)
                purposes = generated_purposes(generated.read_text())
                if not purposes or name in programs:
                    raise ValueError(f"{source}: unexpected XTS test list")
                variants = selection.get(name, {})
                selected = {p for ids in variants.values() for p in ids}
                if not selected.issubset(purposes):
                    raise ValueError(f"{name}: selected purpose absent from the base program")
                programs[name] = {"variants": variants, "unselected": sorted(set(purposes) - selected)}
            inventory[group] = programs
    (out / "inventory.json").write_text(json.dumps(inventory, indent=2) + "\n")


def build_xproto_helpers(upstream, cases, out, flags, env, *, xinput=False):
    """Keep Xst's request, decoding and verdict logic on its real wire transport."""
    source = upstream / "src/libproto"
    names = ("MakeReq SendReq SendSup RcvRep RcvErr RcvEvt DfltVals ResMng Expect "
             "DataMove TestSup ValListMng ShowReq ShowRep ShowErr ShowEvt ShowSup Log "
             "Validate ClientMng TestMng XlibXtst RcvExtRep RcvExtEvt RcvExtErr "
             "ShowExtRep ShowExtReq ShowExtEvt ShowExtErr SendEvt tpstartup").split()
    if xinput:
        names.extend(("MakeXIReq", "SendXIReq"))
        flags = [*flags, "-DINPUTEXTENSION"]
    prefix = "xiproto" if xinput else "xproto"
    objects = []
    for name in [*names, "xproto"]:
        extra = []
        if name in ("XlibXtst", "SendSup"):
            extra.append("-Dwrite=xts_wire_write")
        if name == "XlibXtst":
            # Retain Xst's setup codec. Its socket connectors are discarded.
            extra.extend(["-DXstConnectDisplay=unused_socket_connect",
                          "-DXstDisconnectDisplay=unused_socket_disconnect"])
        if name == "ClientMng":
            extra.append("-Dclose=XstDisconnectDisplay")
        if name == "tpstartup":
            extra.extend(["-Dtpstartup=xts_proto_tpstartup", "-Dtpcleanup=xts_proto_tpcleanup"])
        if name == "TestMng":
            extra.extend(["-Dtet_fork=xts_byte_order_case", "-Dexit=xts_case_exit"])
        obj = out / (prefix + "-" + name + ".o")
        src = (cases if name == "xproto" else source) / (name + ".c")
        if name == "SendXIReq":
            src = corrected_input(src, out)
        run(["emcc", *flags, "-I", source, "-include", cases / "xproto.h",
             *extra, "-c", src, "-o", obj], env=env)
        objects.append(obj)
    archive = out / ("xts-" + prefix + ".a")
    archive.unlink(missing_ok=True)
    run(["emar", "rcs", archive, *objects], env=env)
    return archive


def build_xi_helpers(upstream, out, flags, env):
    """Build upstream XI device discovery, event generation and diagnostic helpers."""
    # XIproto/Miscellaneous also drives devices over a separate Xlib connection.
    names = ("bitcount buildtree checkevent crechild devcntl events extenavail gettime "
             "lookupname makecolmap nextvinf pointer regid startup winh XInput XTestExt").split()
    flags = [*flags, "-DINPUTEXTENSION", "-DXTESTEXTENSION", "-D_PIX_VAL_"]
    objects = []
    for name in [*names, "xi"]:
        source = (HARNESS if name == "xi" else upstream / "src/lib") / (name + ".c")
        if name == "XInput":
            source = corrected_input(source, out)
        extra = []
        if name == "startup":
            # Export init_xinput and its diagnostic tables. The browser harness
            # owns process startup, and two upstream tests define their own baddevice.
            extra = [f"-D{symbol}=upstream_{symbol}" for symbol in
                     ("startup", "cleanup", "focusstartup", "focuscleanup", "rmstartup", "baddevice")]
        if name == "nextvinf":
            extra = ["-Ddefwin=upstream_defwin"]
        if name == "XTestExt":
            extra = ["-I", HARNESS / "xi-support"]
        obj = out / ("xi-" + name + ".o")
        run(["emcc", *flags, *extra, "-c", source, "-o", obj], env=env)
        objects.append(obj)
    archive = out / "xts-xi.a"
    archive.unlink(missing_ok=True)
    run(["emar", "rcs", archive, *objects], env=env)
    return archive


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--xts-src", type=Path, required=True)
    selection = parser.add_mutually_exclusive_group()
    selection.add_argument("--category", action="append")
    selection.add_argument("--xi-suite", choices=("XI", "XIproto"), action="append",
                           help="run every upstream purpose, including unselected cases")
    selection.add_argument("--xt-suite", choices=(*XT_CHAPTERS, "all"),
                           action="append", help="build every purpose in an upstream Intrinsics chapter")
    parser.add_argument("--xt-sdk", type=Path, default=ROOT / "build/xt-direct-client",
                        help="libXt headers and archive built for the direct Xlib ABI")
    parser.add_argument("--protocol-include", type=Path, default=ROOT / "build/protocol-client/include",
                        help="platform headers for libXt, including X11/Xos.h")
    parser.add_argument("--cases-dir", type=Path, default=HARNESS)
    parser.add_argument("--library-dir", type=Path, default=ROOT / "build/emscripten")
    parser.add_argument("--output", type=Path, default=ROOT / "build/xts-direct")
    parser.add_argument("--jobs", type=int, default=min(4, os.cpu_count() or 1))
    args = parser.parse_args()
    xts, lib, cases, out = (p.resolve() for p in
                            (args.xts_src, args.library_dir, args.cases_dir, args.output))
    out.mkdir(exist_ok=True, parents=True)
    plan_file = out / "plan.json"
    plan_file.unlink(missing_ok=True)
    manifests = ([cases / (cat + ".txt") for cat in args.category] if args.category
                 else sorted(cases.glob("*.txt")))
    upstream = xts / "xts5"
    mc = build_mc(xts, out)
    suites = args.xi_suite or args.xt_suite
    if args.xt_suite and "all" in args.xt_suite:
        suites = XT_CHAPTERS
    if suites:
        plan = full_suite_plan(mc, upstream, dict.fromkeys(suites), out)
        # Keep the default expectations when adding the exploratory purposes.
        available = [cases / (name + ".txt") for name in
                     (["intrinsics"] if args.xt_suite else [g.lower() for g in dict.fromkeys(suites)])]
        available = [path for path in available if path.is_file()]
        defaults = {e["name"]: e for e in read_plan(available)} if available else {}
        for entry in plan:
            expected = defaults.get(entry["name"], {}).get("expectedVerdicts")
            if expected:
                entry["expectedVerdicts"] = expected
        manifests = []
    else:
        plan = read_plan(manifests)
    env = dict(os.environ, EM_CACHE=str(lib / "em-cache"))
    env.setdefault("BINARYEN_CORES", "1")
    flags = ["-std=gnu11", "-O1", "-Wno-deprecated-non-prototype",
             "-Wno-implicit-int", "-DXT_X_RELEASE=6", "-DTET_LITE",
             "-I", cases.parents[1] / "include", "-I", cases, "-I", HARNESS,
             "-I", xts / "include", "-I", upstream / "include"]
    common = []
    for source in [HARNESS / "harness.c", HARNESS / "fixtures.c"]:
        obj = out / (source.stem + ".o")
        run(["emcc", *flags, "-c", source, "-o", obj], env=env)
        common.append(obj)
    tet = xts / "src/tet3"
    verdicts = out / "rescode.o"
    run(["emcc", *flags, "-DNOTRACE", "-I", tet / "inc", "-c",
         tet / "dtet2lib/rescode.c", "-o", verdicts], env=env)
    common.append(verdicts)
    helpers = {"badgc.c", "checkevent.c", "lookupname.c", "notmember.c"}
    if args.xt_suite:
        helpers.update((HARNESS / "intrinsics.sources").read_text().split())
    for manifest in manifests:
        extra = manifest.with_suffix(".sources")
        if extra.exists():
            helpers.update(extra.read_text().split())
    if "devcntl.c" in helpers:
        helpers.update({"XTestExt.c", "extenavail.c"})
    objects = []
    for name in sorted(helpers):
        obj = out / (Path(name).stem + ".o")
        options = []
        if name in {"XTestExt.c", "extenavail.c"}:
            options.append("-DXTESTEXTENSION")
        if name == "XTestExt.c":
            # Only its disabled no-XTEST fallback uses Xlib's private display layout.
            options.append("-D_X11_XLIBINT_H_")
        source = HARNESS / name if name == "block.c" else upstream / "src/lib" / name
        run(["emcc", *flags, *options, "-D_PIX_VAL_", "-c", source,
             "-o", obj], env=env)
        objects.append(obj)
    archive = out / "xts-helpers.a"
    archive.unlink(missing_ok=True)
    run(["emar", "rcs", archive, *objects], env=env)
    preambles = {
        (upstream / "lib/mc" / name).read_text().strip(): header
        for name, header in [("mcinclude.mc", "harness.h"), ("mcxcinc.mc", "r5-harness.h"),
                             ("mcxpinc.mc", "harness.h"), ("mcxtinc.mc", "shape-avs/XtTest.h")]
    }

    # Build the XTS font index from the upstream BDF files.
    fonts = sorted((upstream / "fonts").glob("*.bdf"))
    font_dir = out / "fonts.dir"
    font_index = []
    for font in fonts:
        match = re.search(r"^FONT (.+)$", font.read_text(), re.MULTILINE)
        if not match:
            raise ValueError(f"{font}: missing FONT name")
        font_index.append(f"{font.name} {match[1].strip()}")
    font_dir.write_text("\n".join([str(len(fonts)), *font_index, ""]))

    groups = {entry["name"].split("/")[0] for entry in plan}
    if any(group.startswith("Xt") for group in groups):
        xt_sdk = args.xt_sdk.resolve()
        xt_archive = xt_sdk / "lib/libXt.a"
        if not xt_archive.is_file():
            parser.error(f"direct libXt not found at {xt_archive}; build the Xt SDK first")
        run([sys.executable, ROOT / "tools/build-xts-intrinsics-helpers.py", "--xts-src", xts,
             "--xt-sdk", xt_sdk, "--library-dir", lib, "--output", out,
             "--protocol-include", args.protocol_include.resolve()], env=env)
    if groups & {"XI", "XIproto"}:
        xi_archive = build_xi_helpers(upstream, out, flags, env)
        xi_harness = out / "xi-harness.o"
        run(["emcc", *flags, "-DXTS_INPUT_FIXTURES", "-c", HARNESS / "harness.c",
             "-o", xi_harness], env=env)
    protocols = {group: build_xproto_helpers(upstream, HARNESS, out, flags, env,
                                             xinput=group == "XIproto")
                 for group in sorted(groups & {"Xproto", "XIproto"})}

    shape_helpers = []
    if any(e["name"].startswith("SHAPE/") for e in plan):
        avs = HARNESS / "shape-avs"
        upstream_avs = upstream / "src/libXtTest"
        sources = [avs / "environment.c"]
        sources.extend(upstream_avs / name for name in
                       ("avs_xext.c", "check.c", "xhandler.c", "xunexperr.c"))
        for source in sources:
            obj = out / ("shape-" + source.stem + ".o")
            run(["emcc", "-I", avs, *flags, "-c", source, "-o", obj], env=env)
            shape_helpers.append(obj)

    # The R5 Xst connector leaves BIG-REQUESTS disabled, which is required to
    # test a core length field of zero. All serializers and TP bodies are shared.
    core_connector = out / "proto-ClientMng-r5.o"
    if any(e["name"].startswith("Xproto/") and e["name"].endswith("_r5") for e in plan):
        source = upstream / "src/libproto"
        run(["emcc", *flags, "-UXT_X_RELEASE", "-DXT_X_RELEASE=5", "-I", source,
             "-include", HARNESS / "xproto.h", "-Dclose=XstDisconnectDisplay",
             "-c", source / "ClientMng.c", "-o", core_connector], env=env)

    def build(entry):
        name = entry["name"]
        group, program_name = name.split("/")
        test = base_program(name).split("/")[1]
        directory = out / group / program_name
        directory.mkdir(exist_ok=True, parents=True)
        source = upstream / group / test / (test + ".m")
        if not source.is_file():
            source = upstream / group / (test + ".m")
        upstream_source = source
        patch = ROOT / "tools/xts-inputs" / group / (source.name + ".patch")
        if patch.is_file():
            source = corrected_input(source, directory, patch)
        if group.startswith("Xt"):
            source = correct_xt_source(source, directory)
        generated = directory / (test + ".c")
        selected = entry["purposes"]
        variant = ["-m"] if program_name.endswith("_m") else []
        run([mc, *variant, "-a", ",".join(map(str, selected)), "-o", generated, source], cwd=directory)
        program = generated.read_text()
        with TemporaryDirectory(dir=directory) as temp:
            complete = Path(temp) / "complete.c"
            run([mc, *variant, "-o", complete, source], cwd=temp)
            verify_selected_bodies(name, selected, program, complete.read_text())
        refs = generated_purposes(program)
        if sorted(refs) != sorted(selected):
            raise ValueError(f"{name}: generated purposes {refs}, expected {selected}")
        found = [(preamble, header) for preamble, header in preambles.items() if preamble in program]
        if len(found) != 1 or program.count(found[0][0]) != 1:
            raise ValueError(f"{name}: unrecognized XTS header preamble")
        preamble, header = found[0]
        # Use XTS's own declarations for Block_Info, the window hierarchy and input devices.
        core_event_headers = entry["category"] in {"event-hierarchy", "events", "input"}
        if group.startswith("Xt"):
            header = "xt-intrinsics.h"
        if not core_event_headers and group not in ("XI", "XIproto"):
            program = program.replace(preamble, f'#include "{header}"', 1)
        category_header = entry["category"] + ".h"
        headers = [category_header] if (cases / category_header).exists() else []
        grab_test = test in ("XGrabServer", "XUngrabServer", "XCloseDisplay")
        if grab_test:
            headers.append("grab-child.h")
        if headers:
            includes = "".join(f'\n#include "{header}"' for header in headers)
            program, n = re.subn(r"(?m)^#define T_\w+[^\n]*", lambda m: m[0] + includes, program, count=1)
            if n != 1:
                raise ValueError(f"{name}: missing test declaration")
        generated.write_text(program)
        assets = []
        for number in selected:
            for image_name in (f"a{number}.dat", f"a{number}.C.dat"):
                image = upstream / group / test / image_name
                if image.is_file():
                    assets.extend(["--embed-file", f"{image}@/xts/{test}/{image.name}"])
        if test in ("XtCvtStringToFontSet", "XSetFontPath") or re.search(r"=\s*(?:font(?:focus)?|locale)startup\s*;|\b(?:tp)?fontstartup\s*\(", program):
            if not fonts:
                raise ValueError(f"{name}: missing XTS BDF fonts")
            font_mount = "/browser/fonts" if group.startswith("Xt") else "/xts/fonts"
            for asset in [font_dir, *fonts]:
                assets.extend(["--embed-file", f"{asset}@{font_mount}/{asset.name}"])
        # The X/Open keysym tests split their assertions across additional C files.
        test_dir = upstream / group / test
        companions = sorted(test_dir.glob("Test*.c")) if group == "Xopen" else []
        private_flags = ["-I", test_dir, "-D_PIX_VAL_"] if companions else []
        if test in ("XSetErrorHandler", "XSetIOErrorHandler"):
            companions.append(HARNESS / "error-child.c")
            private_flags.append("-sEXIT_RUNTIME=1")
        children = sorted(test_dir.glob("Test*.c")) if group.startswith("Xlib") else []
        if children or test in ("XCloseDisplay", "XConnectionNumber", "XSetIOErrorHandler"):
            private_flags.append("-DT_" + test)
            companions.append(HARNESS / "single-child.c")
        if grab_test:
            companions.append(HARNESS / "grab-child.c")
            private_flags.append("-Wl,--wrap=X11WasmJsWaitForEvent")
        if children:
            private_flags.append("-DXTS_EXEC_CHILDREN")
            # TET normally execs these standalone checkers. Keep each source
            # intact and give its entry point and boilerplate private names.
            for child in children:
                obj = directory / (child.stem + ".o")
                symbols = ["-D" + symbol + "=" + child.stem + "_" + symbol
                           for symbol in ("tet_main", "tet_testlist", "TestName", "ntests")]
                run(["emcc", *flags, *symbols, "-D_PIX_VAL_", "-c", child, "-o", obj], env=env)
                companions.append(obj)
            if test == "XGetDefault":
                for source_name, filename in (("Xdefaults", ".Xdefaults"),
                                              ("EnvXdefaults", "EnvXdefaults"),
                                              ("HstXdefaults", "HstXdefaults")):
                    assets.extend(["--embed-file", f"{test_dir / source_name}@/{filename}"])
        if core_event_headers:
            private_flags.append("-D_PIX_VAL_")
        support = list(common)
        if group.startswith("Xt"):
            # All Xlib symbols come from the direct archive. X.Org platform headers
            # provide Xos/Xfuncs for Xt and its Athena test fixtures.
            if group == "Xt13" and test in {"XtMalloc", "XtCalloc", "XtRealloc", "XtFree", "XtNew", "XtNewString"}:
                # AVS probes the largest successful allocation, then exercises a
                # real allocation failure without consuming the browser's heap.
                private_flags.extend(["-sMAXIMUM_MEMORY=32MB", "-sABORTING_MALLOC=0"])
            extra, options = xt_program_files(upstream_source, directory, HARNESS)
            companions.extend(correct_xt_source(file, directory) if file.parent == directory else file
                              for file in extra)
            if name in {"Xt9/XtGrabButton", "Xt9/XtGrabKey", "Xt9/XtGrabKeyboard",
                        "Xt9/XtUngrabButton", "Xt9/XtUngrabKey", "Xt9/XtUngrabKeyboard",
                        "Xt12/XtRegisterGrabAction"}:
                private_flags.append("-DXTESTEXTENSION")
            private_flags.extend(["-I", xt_sdk / "include", "-I", args.protocol_include.resolve(), *options])
            support.extend([HARNESS / "shape-avs/environment.c", HARNESS / "intrinsics-fixtures.c",
                            out / "xts-intrinsics.a", xt_archive])
        if group == "SHAPE":
            support.extend(shape_helpers)
        if group == "Xproto" and program_name.endswith("_r5"):
            support.append(core_connector)
        if group in protocols:
            # Xst's connection setup readers put a 131200-byte buffer on the C stack.
            private_flags.extend(["-sSTACK_SIZE=256KB", "-sSTACK_OVERFLOW_CHECK=2"])
            support.append(protocols[group])
        if group in ("XI", "XIproto"):
            support[0] = xi_harness
            support.append(xi_archive)
            private_flags.extend(["-DINPUTEXTENSION", "-D_PIX_VAL_",
                                  "-DXOpenDisplay=xts_xi_open_display",
                                  "-Dopendisplay=xts_xi_opendisplay"])
            if group == "XIproto":
                private_flags.extend(["-include", HARNESS / "xproto.h",
                                      "-DMake_XInput_Req=xts_device_request"])
        run(["emcc", *flags, *private_flags, generated, *companions, *support,
             archive, lib / "libx11wasm.a",
             "--pre-js", lib / "js/browser/dom.js", "--js-library", lib / "js/emscripten/library.js",
             "-sAUTO_JS_LIBRARIES=0", "-sMODULARIZE", "-sEXPORT_NAME=createDirectXts", "-sENVIRONMENT=web",
             "-sASYNCIFY", "-sALLOW_MEMORY_GROWTH", "-sEXPORTED_RUNTIME_METHODS=ccall",
             *assets, "-o", out / entry["script"]], env=env)
        print(name, flush=True)

    with ThreadPoolExecutor(args.jobs) as pool:
        list(pool.map(build, plan))
    write_inventory(mc, upstream, plan, out, all_chapters=not (args.category or suites))
    plan_file.write_text(json.dumps(plan, indent=2) + "\n")
    print(f"Built {len(plan)} XTS programs, {sum(len(e['purposes']) for e in plan)} purposes")


if __name__ == "__main__":
    main()
