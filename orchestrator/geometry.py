"""Optional SolidCraft -> Blender assets for the raylib slide compositor."""
import json
import math
import os
from pathlib import Path
import shutil
import subprocess

from orchestrator.validator import REPO_ROOT

BLENDER_SCRIPT = REPO_ROOT / "backends/blender/geometry.py"
EXPORTS = ("model.step", "model.3mf", "model.obj")


def geometry_params(scene, fps, duration):
    model = scene["model"]
    dims = scene["dimensions"]
    anim = scene.get("animation", {})
    height = dims["height"]
    if model == "cylinder":
        radius = dims["radius"]
        label = f"r = {radius} mm    h = {height} mm"
        formula = "V = πr²h"
        volume = math.pi * radius**2 * height
    else:
        length, width = dims["length"], dims["width"]
        label = f"{length} × {width} × {height} mm"
        formula = "V = l × w × h"
        volume = length * width * height
    views = max(1, round(fps * min(1.5, duration * 0.5))) if anim.get("rotate", True) else 1
    number = f"{volume:,.3f}".rstrip("0").rstrip(".") if volume >= 0.001 else f"{volume:.6g}"
    sign = "=" if float(number.replace(",", "")) == volume else "≈"
    return dict(model=model, dimensions=dims, backend="solidcraft", renderer="blender",
                views=views, label=label if anim.get("showDimensions", True) else "",
                formula=formula, result=f"V {sign} {number} mm³", volume=volume)


def resolve_tools(lesson):
    if not any(s["type"] == "precision_geometry" for s in lesson["scenes"]):
        return {}
    tools = {}
    for key, default in [("SOLIDCRAFT_CLI", "solidcraft-cli"), ("BLENDER_BIN", "blender")]:
        exe = shutil.which(os.environ.get(key, default))
        if not exe:
            raise RuntimeError(f"Precision geometry requires {default}. Install it or set {key}.")
        tools[key] = str(Path(exe).resolve())
    return tools


def validate_body(report, params):
    bodies = report["bodies"]
    if len(bodies) != 1 or bodies[0]["closed"] is not True:
        raise ValueError("SolidCraft must produce one closed solid")
    body = bodies[0]
    d = params["dimensions"]
    xy = [2*d["radius"]]*2 if params["model"] == "cylinder" else [d["length"], d["width"]]
    box = body["bbox"]
    for axis, expected in enumerate([*xy, d["height"]]):
        actual = box["max"][axis] - box["min"][axis]
        if not math.isclose(actual, expected, abs_tol=1e-6):
            raise ValueError("SolidCraft dimensions differ from lesson")
    if not math.isclose(body["volume_mm3"], params["volume"], rel_tol=1e-5):
        raise ValueError("SolidCraft volume differs from lesson")


def run_tool(cmd, folder, timeout):
    try:
        proc = subprocess.run(cmd, cwd=folder, capture_output=True, text=True,
                              errors="replace", timeout=timeout)
    except subprocess.TimeoutExpired as exc:
        raise RuntimeError(f"{cmd[0]} timed out for {folder.name}") from exc
    if proc.returncode:
        raise RuntimeError(f"{cmd[0]} failed for {folder.name}: {proc.stdout[-1200:]} {proc.stderr[-1200:]}")
    return proc.stdout


def export_solid(folder, params, cli):
    dims = dict(params["dimensions"])
    del dims["unit"]
    dims["base" if params["model"] == "cylinder" else "corner"] = [0, 0, 0]
    script = {"commands": [{"command": "solid." + params["model"], "params": dims}]}
    (folder / "design.json").write_text(json.dumps(script, indent=2), encoding="utf-8")
    cmd = [cli, "run", "design.json", "--quality", "fine"]
    for name in EXPORTS:
        cmd.extend(["--out", name])
    report = run_tool(cmd, folder, 300)
    validate_body(json.loads(report), params)
    (folder / "measurements.json").write_text(report, encoding="utf-8")


def prepare_geometry(timeline, staging, tools):
    for scene in timeline["scenes"]:
        if scene["type"] != "precision_geometry":
            continue
        folder = staging / "geometry" / scene["id"]
        folder.mkdir(parents=True)
        params = scene["params"]
        export_solid(folder, params, tools["SOLIDCRAFT_CLI"])
        size = round(timeline["video"]["width"] * 820 / 1920)
        run_tool([tools["BLENDER_BIN"], "-b", "--factory-startup", "--disable-autoexec",
                  "--python-exit-code", "1", "--python", str(BLENDER_SCRIPT), "--",
                  str(folder.resolve()), str(size), str(params["views"]), str(params.get("cyclesSamples",0))], folder, 1800)
        if not assets_complete(folder, params["views"]):
            raise RuntimeError(f"Incomplete geometry assets for {scene['id']}")


def assets_complete(folder: Path, views: int):
    files = [*EXPORTS, "model.blend", "design.json", "measurements.json", *(f"{i}.png" for i in range(views))]
    return all((folder / name).is_file() and (folder / name).stat().st_size for name in files)
