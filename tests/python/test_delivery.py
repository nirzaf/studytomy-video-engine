import json
from types import SimpleNamespace

import pytest

from orchestrator import delivery


def example(tmp_path, key="river"):
    job = tmp_path / "output" / key / "production"
    job.mkdir(parents=True)
    (job / "manifest.json").write_text(json.dumps(dict(
        lesson_id=key, mock_tts=False, inspection={"ok": True})))
    (job / "output.mp4").write_bytes(b"123456789")
    (job / "geometry").mkdir()
    (job / "geometry" / "model.blend").write_bytes(b"asset")
    return job


def test_local_first(tmp_path, monkeypatch):
    monkeypatch.setattr(delivery.Path, "home", lambda: tmp_path)
    for key in ("DROPBOX_ACCESS_TOKEN", "DROPBOX_REFRESH_TOKEN"):
        monkeypatch.delenv(key, raising=False)
    job = example(tmp_path)
    status = delivery.deliver(job, {"id": "river"})
    assert status["dropbox"] == "pending"
    plan = json.loads(delivery.Path(status["receipt"]).read_text())
    assert plan["dropbox"].startswith("/Studytomy Videos/river/production-")
    assert len(plan["files"]) == 4
    local = delivery.Path(plan["local"])
    assert (local / "geometry/model.blend").read_bytes() == b"asset"
    (job / "output.mp4").write_bytes(b"updated")
    assert delivery.deliver(job)["receipt"] != status["receipt"]
    assert (local / "output.mp4").read_bytes() == b"123456789"
    assert delivery.deliver(example(tmp_path, "clouds"))["receipt"] != status["receipt"]


def test_sdk_resume_and_conflict(tmp_path, monkeypatch):
    pytest.importorskip("dropbox")
    from dropbox.files import FolderMetadata
    job = example(tmp_path)
    receipt = delivery.stage(job, base=tmp_path / "local")
    monkeypatch.setattr(delivery, "CHUNK", 4)

    class Fake:
        data = {}
        fail = True

        def files_get_metadata(self, path):
            return self.data.get(path)

        def files_create_folder_v2(self, path):
            self.data[path] = FolderMetadata(name=path.split("/")[-1], id="id:x")

        def files_upload_session_start(self, data):
            self.buffer = data
            return SimpleNamespace(session_id="id")

        def files_upload_session_append_v2(self, data, cursor):
            assert cursor.offset == len(self.buffer)
            if self.fail:
                self.fail = False
                raise ConnectionError()
            self.buffer += data

        def files_upload_session_finish(self, data, cursor, commit):
            assert cursor.offset == len(self.buffer)
            p = tmp_path / "received"
            p.write_bytes(self.buffer + data)
            assert commit.path not in self.data
            self.data[commit.path] = SimpleNamespace(
                size=p.stat().st_size, content_hash=delivery.content_hash(p))

    db = Fake()
    with pytest.raises(ConnectionError):
        delivery.sync(receipt, db)
    delivery.sync(receipt, db)
    delivery.sync(receipt, db)
    assert all(x["verified"] for x in json.loads(receipt.read_text())["files"])
    entry = json.loads(receipt.read_text())["files"][0]
    db.data[entry["destination"]].content_hash = "different"
    with pytest.raises(FileExistsError):
        delivery.sync(receipt, db)
