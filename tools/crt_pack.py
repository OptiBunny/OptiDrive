"""Build the fixed Retro Crisis DOS shader chain. Never load player-supplied code."""
import argparse
import json
from pathlib import Path, PurePosixPath, PureWindowsPath
import posixpath
import re
import subprocess
import tempfile

import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from prepare_crt import GUEST_ROOT, verify_assets
from crt_signals import signal_passes

MODES = ("Low Res - Clean", "Low Res - Dirty", "High Res - Clean", "High Res - Dirty")
SCREENS = ("1080p", "1440p", "4K")


def reference(directory, name, assets):
    """Resolve references within the verified manifest without reopening any files."""
    if not name or PureWindowsPath(name).anchor:
        raise ValueError("Expected a relative CRT reference")
    key = posixpath.normpath(directory / name.replace("\\", "/"))
    if key not in assets:
        raise ValueError("Unverified CRT reference")
    return PurePosixPath(key)


def preset(path, assets, seen=()):
    if path in seen or len(seen) > 5:
        raise ValueError("Invalid preset reference")
    result = {}
    for line in assets[path.as_posix()].decode("utf-8-sig").splitlines():
        if line.startswith("#reference "):
            base = reference(path.parent, line.split('"')[1], assets)
            result.update(preset(base, assets, seen + (path,)))
        elif "=" in line:
            key, value = line.split("=", 1)
            result[key.strip()] = value.strip().strip('"')
    return result


def translate(src, stage, tmp, args):
    # The pinned Slang shaders share a preamble followed by vertex/fragment sections.
    current = None
    lines = []
    for line in src.splitlines():
        if line.startswith("#pragma stage "):
            current = line.split()[2]
        elif not line.startswith("#pragma parameter") and current in (None, stage):
            lines.append(line)
    profile = "vs_5_0" if stage == "vertex" else "ps_5_0"
    (tmp / "pass.glsl").write_text("\n".join(lines) + "\n", encoding="utf-8")
    for cmd in [
        [args.glslang, "-V", "-S", stage[:4], "-o", "pass.spv", "pass.glsl"],
        [args.cross, "pass.spv", "--hlsl", "--shader-model", "50",
         "--hlsl-auto-binding", "cbv", "--output", "pass.hlsl"],
        [args.compiler, profile, "pass.hlsl", "pass.cso", "pass.json"],
    ]:
        result = subprocess.run(cmd, cwd=tmp, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        if result.returncode:
            raise RuntimeError(f"{Path(cmd[0]).name} ({stage}) failed {result.returncode}\n"
                               + result.stdout.decode("utf-8", "replace"))
    return (tmp / "pass.cso").read_bytes(), json.loads((tmp / "pass.json").read_text())


def emit_blob(out, name, data):
    print(f"static const unsigned char {name}[] = {{", file=out)
    for i in range(0, len(data), 24):
        print(",".join(map(str, data[i:i+24])) + ",", file=out)
    print("};", file=out)
    return "{" + name + ",sizeof " + name + "}"


def array(values):
    return "{" + ",".join(str(v) for v in values) + "}"


# Dynamic fields come from the current frame. The rest are fixed by the
# original presets, in screen-height order and then enum CrtMode order.
DYNAMIC = {"MVP": ("MATRIX", 64), "FrameCount": ("FRAME", 4),
           "OriginalSize": ("ORIGINAL_SIZE", 16), "SourceSize": ("SOURCE_SIZE", 16),
           "OutputSize": ("OUTPUT_SIZE", 16)}


def stage_info(out, name, stage, presets, defaults):
    code, meta = stage
    blob = emit_blob(out, name, code)
    blocks = []
    for buf in meta["buffers"]:
        fields = []
        if buf["slot"] != len(blocks) or buf["size"] > 512 or len(blocks) >= 2:
            raise ValueError(f"Unrecognized constant buffer in {name}")
        for var in buf["vars"]:
            key = var["name"].split("_", 1)[1]
            kind, size = DYNAMIC.get(key, ("SCALAR", 4))
            if size != var["size"] or var["offset"] + size > buf["size"]:
                raise ValueError(f"Unsupported field {key}")
            values = [0]
            if kind == "SCALAR":
                values = [float(p.get(key, defaults[key])) for p in presets]
            fields.append(array([var["offset"], "CRT_" + kind, array(values)]))
        field_name = name + "_fields_" + str(buf["slot"])
        print(f"static const Field {field_name}[] = {array(fields)};", file=out)
        blocks.append(array([buf["size"], len(fields), field_name]))
    return array([blob, array(blocks or ["{0,0,NULL}"])])


def bindings(meta, index, config, aliases):
    samplers = {s["slot"]: s["name"] for s in meta["samplers"]}
    result = []
    for tex in meta["textures"]:
        slot, key = tex["slot"], tex["name"]
        if not 0 <= slot < 16 or samplers.pop(slot, "") != "_" + key + "_sampler":
            raise ValueError(f"Unsupported sampler for {key}")
        if key == "Source":
            image = index - 1
        elif key == "OriginalHistory0":
            image = -1
        elif key.endswith("Feedback"):
            image = aliases[key.removesuffix("Feedback")] + int(config["shaders"])
        elif key in aliases:
            image = aliases[key]
        else:
            raise ValueError(f"Unexpected shader input {key}")
        if image == index or index < image < int(config["shaders"]):
            raise ValueError(f"Forward reference {key}")
        source = image % int(config["shaders"]) + 1 if image >= 0 else index
        linear = config[f"filter_linear{source}"] == "true"
        result.append(array([slot, image, int(linear)]))
    if samplers:
        raise ValueError("Unexpected sampler bindings")
    return result


def pack(out, assets, args, tmp):
    root = PurePosixPath("shaders_slang/retro crisis")
    paths = [root / (screen + " Flat") / ("RC GDV-NTSC - DOS - " + mode + ".slangp")
             for screen in SCREENS for mode in MODES]
    presets = [preset(p, assets) for p in paths]
    config = presets[0]
    passes = int(config["shaders"])
    directory = root / "4K Flat"
    aliases = {config[f"alias{i}"]: i for i in range(passes) if config[f"alias{i}"]}
    if passes != 18:
        raise ValueError("Unexpected preset layout")
    # Resolve the original preset names against our four built-in stages.
    # No stock, NTSC-Adaptive or PNG file from an old cache is read.
    assets = dict(assets)
    prefix = "shaders_slang/" + GUEST_ROOT + "advanced/"
    for name, program in signal_passes(presets).items():
        assets[prefix + name] = program.encode("utf-8")
    shaders = {}
    stages = []
    for i in range(passes):
        path = reference(directory, config[f"shader{i}"], assets)
        if path not in shaders:
            print("Building", path.name, flush=True)
            src = assets[path.as_posix()].decode("utf-8-sig")
            if path.name == "pre-shaders-afterglow.slang":
                # All twelve profiles bypass color lookup. Specialize that branch
                # at compile time. Any remaining LUT sampler fails bindings().
                default = re.search(r'^#pragma parameter TNTC\s+"[^"]*"\s+(\S+)', src, re.M)
                if (not default or any(float(p.get("TNTC", default[1])) != 0 for p in presets)
                        or src.count("#define TNTC params.TNTC") != 1):
                    raise ValueError("Expected disabled CRT color lookup")
                src = src.replace("#define TNTC params.TNTC", "#define TNTC 0.0")
            vs, ps = [translate(src, stage, tmp, args) for stage in ("vertex", "fragment")]
            if vs[1]["textures"] or vs[1]["samplers"] or vs[1]["inputs"] != [
                    {"semantic": "TEXCOORD", "index": 0, "mask": 15},
                    {"semantic": "TEXCOORD", "index": 1, "mask": 3}]:
                raise ValueError("Unsupported vertex layout")
            defaults = dict(re.findall(r'^#pragma parameter\s+(\S+)\s+"[^"]*"\s+(\S+)', src, re.M))
            shaders[path] = (stage_info(out, f"vs{i}", vs, presets, defaults),
                             stage_info(out, f"ps{i}", ps, presets, defaults), ps[1])
        vertex, pixel, metadata = shaders[path]
        inputs = bindings(metadata, i, config, aliases)
        if config[f"srgb_framebuffer{i}"] != "false" or config[f"wrap_mode{i}"] != "clamp_to_border":
            raise ValueError("Unrecognized framebuffer or sampler")

        def dimension(axis):
            kind = config[f"scale_type_{axis}{i}"]
            scale = float(config[f"scale_{axis}{i}"])
            return array([{"source": "CRT_RELATIVE", "viewport": "CRT_VIEWPORT", "absolute": "CRT_FIXED"}[kind], scale])

        fp = config[f"float_framebuffer{i}"] == "true"
        mip = config.get(f"mipmap_input{i+1}") == "true"
        stages.append(array([vertex, pixel, dimension("x"), dimension("y"),
                             int(fp), int(mip), len(inputs), array(inputs)]))
    print("static const Pass passes[] = {\n" + ",\n".join(stages) + "\n};", file=out)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("glslang", "cross", "compiler", "assets", "output"):
        parser.add_argument("--" + name, type=Path, required=True)
    args = parser.parse_args()
    assets = verify_assets(args.assets)
    args.output.parent.mkdir(exist_ok=True, parents=True)
    with tempfile.TemporaryDirectory(dir=args.output.parent) as temp:
        tmp = Path(temp)
        result = tmp / "crt_data.h"
        with result.open("w", encoding="ascii", newline="\n") as out:
            pack(out, assets, args, tmp)
        result.replace(args.output)


if __name__ == "__main__":
    main()
