"""Local-first delivery. No Dropbox credentials are sent to render workers."""
from __future__ import annotations

import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import tempfile

ROOT = "/Studytomy Videos"
CHUNK = 8 * 1024 * 1024


def content_hash(path):
    """Dropbox content hash for verification, including multi-block files."""
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        while block := stream.read(4 * 1024 * 1024):
            digest.update(hashlib.sha256(block).digest())
    return digest.hexdigest()


def save(path, value):
    with tempfile.NamedTemporaryFile(dir=path.parent, delete=False, mode="w", encoding="utf8") as f:
        json.dump(value, f, indent=2, ensure_ascii=False)
    os.replace(f.name, path)


def stage(job, lesson=None, extras=(), base=None):
    job = Path(job).resolve()
    manifest = json.loads((job / "manifest.json").read_text(encoding="utf8"))
    key = manifest["lesson_id"]
    if not re.fullmatch("[a-z0-9][a-z0-9_-]{0,63}", key) or job.parent.name != key:
        raise ValueError("Expected output/<lesson-id>/<render> matching the manifest")
    if manifest["mock_tts"] or not manifest["inspection"]["ok"]:
        raise ValueError("Only verified, non-mock renders can be delivered")
    if not re.fullmatch("[A-Za-z0-9_-]+", job.name):
        raise ValueError("Invalid render name")
    if not (job / "output.mp4").is_file():
        raise FileNotFoundError(job / "output.mp4")
    files = {}

    def add(path, name):
        if path.is_symlink() or not path.is_file():
            raise ValueError(f"Expected regular file: {path}")
        if name.casefold() in files or any(c in name for c in '<>:"|?*\\'):
            raise ValueError(f"Unsupported or duplicate filename: {name}")
        files[name.casefold()] = (name, path)

    for p in sorted(job.rglob("*")):
        if any(part.startswith(".") for part in p.relative_to(job).parts):
            continue
        if p.is_symlink() or not p.resolve().is_relative_to(job):
            raise ValueError(f"Unsafe render path: {p}")
        if p.is_file():
            add(p, p.relative_to(job).as_posix())
    if lesson:
        if isinstance(lesson, Path):
            lesson = json.loads(lesson.read_text(encoding="utf-8-sig"))
        if lesson["id"] != key:
            raise ValueError("Lesson ID mismatch")
        save(job / ".source.json", lesson)
    if (job / ".source.json").is_file():
        add(job / ".source.json", "lesson.json")
    for p in map(Path, extras):
        if p.is_dir() and not p.is_symlink():
            for item in sorted(p.rglob("*")):
                if any(part.startswith(".") for part in item.relative_to(p).parts):
                    continue
                if item.is_symlink() or not item.resolve().is_relative_to(p.resolve()):
                    raise ValueError(f"Unsafe extra path: {item}")
                if item.is_file():
                    add(item, item.relative_to(p.parent).as_posix())
        else:
            add(p, p.name)
    library = Path(base or Path.home() / "Videos" / "Studytomy")
    run = job.name
    if run in ("preview", "production"):
        run += "-" + content_hash(job / "output.mp4")[:16]
    local = library / key / run
    remote = f"{ROOT}/{key}/{run}"
    results = []
    for name, source in files.values():
        target = local / name
        digest = content_hash(source)
        if target.exists() and content_hash(target) != digest:
            # Preserve both revisions when a report or other artifact changes.
            name = f"Revisions/{digest[:16]}/{name}"
            target = local / name
        target.parent.mkdir(parents=True, exist_ok=True)
        if not target.exists():
            with tempfile.NamedTemporaryFile(dir=target.parent, delete=False) as f:
                tmp = Path(f.name)
            try:
                shutil.copyfile(source, tmp)
                if content_hash(tmp) != digest:
                    raise IOError(f"Copy verification failed for {name}")
                os.replace(tmp, target)
            finally:
                tmp.unlink(missing_ok=True)
        elif content_hash(target) != digest:
            raise FileExistsError(target)
        results.append(dict(source=str(target), destination=f"{remote}/{name}",
                            size=target.stat().st_size, content_hash=digest))
    receipt = library / ".delivery" / key / (run + ".json")
    receipt.parent.mkdir(parents=True, exist_ok=True)
    previous = json.loads(receipt.read_text(encoding="utf8"))["files"] if receipt.exists() else []
    merged = {f["destination"]: f for f in previous + results}
    for item in merged.values():
        item.pop("verified", None)
    save(receipt, dict(local=str(local), dropbox=remote, files=list(merged.values())))
    return receipt


def upload(db, entry):
    from dropbox.files import CommitInfo, UploadSessionCursor, WriteMode
    path = Path(entry["source"])
    if content_hash(path) != entry["content_hash"]:
        raise ValueError(f"Local file changed: {path}")
    dest = entry["destination"]
    with path.open("rb") as stream:
        if entry["size"] <= CHUNK:
            return db.files_upload(stream.read(), dest, mode=WriteMode.add, strict_conflict=True)
        session = db.files_upload_session_start(stream.read(CHUNK))
        cursor = UploadSessionCursor(session.session_id, stream.tell())
        while entry["size"] - stream.tell() > CHUNK:
            db.files_upload_session_append_v2(stream.read(CHUNK), cursor)
            cursor.offset = stream.tell()
        return db.files_upload_session_finish(stream.read(), cursor,
            CommitInfo(dest, mode=WriteMode.add, strict_conflict=True))


def sync(receipt, db):
    from dropbox.exceptions import ApiError
    from dropbox.files import FolderMetadata
    plan = json.loads(receipt.read_text(encoding="utf8"))
    folders = set()

    def metadata(path):
        try:
            return db.files_get_metadata(path)
        except ApiError as exc:
            if exc.error.is_path() and exc.error.get_path().is_not_found():
                return None
            raise

    for item in plan["files"]:
        dest = item["destination"]
        parent = ""
        for segment in dest.split("/")[1:-1]:
            parent += "/" + segment
            if parent not in folders:
                existing = metadata(parent)
                if existing is None:
                    db.files_create_folder_v2(parent)
                elif not isinstance(existing, FolderMetadata):
                    raise FileExistsError(parent)
                folders.add(parent)
        remote = metadata(dest)
        if remote is None:
            upload(db, item)
            remote = metadata(dest)
        if (getattr(remote, "size", None) != item["size"] or
                getattr(remote, "content_hash", None) != item["content_hash"]):
            raise FileExistsError(f"Dropbox verification or name conflict: {dest}")
        item["verified"] = True
        save(receipt, plan)


def deliver(job, lesson=None, extras=()):
    receipt = stage(job, lesson, extras)
    return send(receipt)


def send(receipt):
    status = {"receipt": str(receipt), "dropbox": "pending"}
    token = os.getenv("DROPBOX_ACCESS_TOKEN")
    refresh = os.getenv("DROPBOX_REFRESH_TOKEN")
    if token or refresh:
        try:
            import dropbox
            with dropbox.Dropbox(oauth2_access_token=token, oauth2_refresh_token=refresh,
                                 app_key=os.getenv("DROPBOX_APP_KEY"),
                                 app_secret=os.getenv("DROPBOX_APP_SECRET"),
                                 timeout=120, max_retries_on_error=3) as client:
                sync(receipt, client)
            status["dropbox"] = "verified"
        except Exception as exc:
            status["problem"] = type(exc).__name__
    return status


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("job", type=Path, nargs="?")
    parser.add_argument("--retry", type=Path, help="Retry an existing local delivery receipt")
    parser.add_argument("--lesson", type=Path)
    parser.add_argument("--extra", action="append", type=Path, default=[])
    args = parser.parse_args()
    if args.retry:
        if args.job or args.lesson or args.extra:
            parser.error("Use --retry alone")
        library = Path.home() / "Videos" / "Studytomy"
        receipt = args.retry.resolve()
        if not receipt.is_relative_to((library / ".delivery").resolve()):
            parser.error("Expected a local Studytomy delivery receipt")
        key, run = receipt.parent.name, receipt.stem
        plan = json.loads(receipt.read_text(encoding="utf8"))
        for item in plan["files"]:
            relative = Path(item["source"]).resolve().relative_to((library / key / run).resolve())
            if item["destination"] != f"{ROOT}/{key}/{run}/{relative.as_posix()}":
                parser.error("Unexpected Dropbox destination")
        result = send(receipt)
    elif args.job:
        result = deliver(args.job, args.lesson, args.extra)
    else:
        parser.error("Provide an output directory or --retry RECEIPT")
    print(json.dumps(result))
    raise SystemExit(0 if result["dropbox"] == "verified" else 2)
