# /// script
# requires-python = ">=3.11"
# dependencies = ["daytona==0.240.0", "jsonschema"]
# ///
"""Render one geometry lesson on one ephemeral Daytona Spot GPU."""
import hashlib
import io
import json
import os
from pathlib import Path
import sys
import time
import uuid
import zipfile

from daytona import CreateSandboxFromImageParams, Daytona, DaytonaConfig, GpuType, Resources

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from orchestrator.validator import load_and_validate_lesson


def package(lesson):
    data = io.BytesIO()
    with zipfile.ZipFile(data, "w", zipfile.ZIP_DEFLATED) as z:
        z.writestr("lesson.json", json.dumps(lesson))
        for pattern in ("engine/**/*.cpp", "engine/**/*.hpp", "tests/cpp/*.cpp",
                        "CMakeLists.txt", "orchestrator/*.py", "schemas/*.json",
                        "assets/branding/palette.json", "backends/blender/*.py",
                        "scripts/spot_render.sh"):
            for path in ROOT.glob(pattern):
                z.writestr(path.relative_to(ROOT).as_posix(), path.read_bytes().replace(b"\r\n", b"\n"))
    return data.getvalue()


def connect():
    """Use SDK credentials or the active Windows v0 API key profile."""
    if os.getenv("DAYTONA_API_KEY") or os.getenv("DAYTONA_JWT_TOKEN"):
        return Daytona()
    if os.name == "nt":
        config = Path(os.environ["APPDATA"]) / "daytona" / "config.json"
        if config.is_file():
            data = json.loads(config.read_text(encoding="utf-8"))
            for profile in data["profiles"]:
                if profile["id"] != data["activeProfile"]:
                    continue
                api = profile["api"]
                url = api["url"].rstrip("/")
                if api.get("key") and url in ("https://app.daytona.io/api", "https://app.daytona.com/api"):
                    return Daytona(DaytonaConfig(api_key=api["key"], api_url=url))
    return Daytona()


def main(path):
    lesson = load_and_validate_lesson(path)
    if lesson["id"] != "year6-blood-journey" and not any(s["type"] == "precision_geometry" for s in lesson["scenes"]):
        raise ValueError("A precision_geometry scene is required for this GPU job")
    payload = package(lesson)
    client = connect()
    name = "studytomy-" + uuid.uuid4().hex[:12]
    print("Requesting Spot only:", name, flush=True)
    start = time.time()
    sandbox = None
    try:
        sandbox = client.create(CreateSandboxFromImageParams(
            name=name, image="pytorch/pytorch:2.11.0-cuda12.8-cudnn9-runtime",
            resources=Resources(gpu=1, gpu_type=[GpuType.RTX_4090, GpuType.L40S]),
            spot=True, auto_delete_interval=0, ttl_minutes=20, public=False,
        ), timeout=300)
        if sandbox.spot is not True:
            raise RuntimeError("Daytona did not confirm a Spot allocation")
        print("Spot confirmed", sandbox.id, sandbox.gpu_type, flush=True)
        sandbox.fs.upload_file(payload, "/tmp/study.zip")

        def run(command):
            response = sandbox.process.exec(command, timeout=60)
            if response.exit_code:
                raise RuntimeError(response.result[-1800:])
            return response.result.strip()

        run("python -m zipfile -e /tmp/study.zip /tmp/study")
        run("nohup bash -c 'bash /tmp/study/scripts/spot_render.sh; echo $? >/tmp/status' "
            ">/tmp/render.log 2>&1 </dev/null &")
        deadline = time.monotonic() + 900
        while time.monotonic() < deadline:
            status = run("cat /tmp/status 2>/dev/null || echo running")
            if status != "running":
                break
            print(run("tail -1 /tmp/render.log")[-200:], flush=True)
            time.sleep(8)
        if status != "0":
            raise RuntimeError(run("tail -25 /tmp/render.log")[-2400:])
        digest = run("sha256sum /tmp/result.zip").split()[0]
        data = sandbox.fs.download_file("/tmp/result.zip")
        if hashlib.sha256(data).hexdigest() != digest:
            raise ValueError("Downloaded video package checksum mismatch")
        target = ROOT / "output" / lesson["id"] / name
        target.mkdir(parents=True)
        with zipfile.ZipFile(io.BytesIO(data)) as z:
            if z.testzip() or not json.loads(z.read("manifest.json"))["inspection"]["ok"]:
                raise ValueError("Invalid video package")
            z.extractall(target)
        manifest_path = target / "manifest.json"
        manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
        for key, remote in manifest["artifacts"].items():
            manifest["artifacts"][key] = str(target / Path(remote).name)
        manifest["inspection"]["file"] = str(target / "output.mp4")
        manifest_path.write_text(json.dumps(manifest, indent=2), encoding="utf-8")
        (target / "spot.json").write_text(json.dumps(dict(
            requested=start, downloaded=time.time(), spot=True, gpu=sandbox.gpu_type.value, sha256=digest, sandbox=sandbox.id)))
        print("Downloaded", target, flush=True)
    finally:
        if sandbox is None:
            # A create timeout can occur after the sandbox was allocated.
            from daytona import DaytonaNotFoundError
            try:
                sandbox = client.get(name)
            except DaytonaNotFoundError:
                pass
        if sandbox is not None:
            client.delete(sandbox, wait=True)
            print("Deleted", name, time.time(), flush=True)


if __name__ == "__main__":
    main(Path(sys.argv[1]))
