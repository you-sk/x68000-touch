"""Apply the iPhone changes to the pinned upstream sources in work/."""
import hashlib
import json
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parent
PINS = {
    "RetroArch": "f37a04cbc3735a080dde4ddf72ae24011994f844",
    "px68k-libretro": "b88d0922537d018a75d7be7aa03a54e26329a9a7",
}


def digest(data):
    return hashlib.sha256(data).hexdigest()


def prepare():
    pending = {}
    for name, revision in PINS.items():
        repo = ROOT / "work" / name
        if not repo.exists():
            repo.parent.mkdir(exist_ok=True)
            subprocess.run(["git", "clone", "--no-checkout", "--filter=blob:none",
                            f"https://github.com/libretro/{name}.git", str(repo)], check=True)
            subprocess.run(["git", "-C", str(repo), "checkout", "--detach", revision], check=True)
        head = subprocess.check_output(["git", "-C", str(repo), "rev-parse", "HEAD"], text=True).strip()
        if head != revision:
            raise SystemExit(f"対象コミットを確認してください: {repo}")
        changes = json.loads((ROOT / "changes" / f"{name}.json").read_text())
        for filename, change in changes.items():
            path = repo / filename
            data = path.read_bytes()
            if digest(data) == change["after"]:
                continue
            if digest(data) in change.get("previous", []):
                data = subprocess.check_output(["git", "-C", str(repo), "show", f"{revision}:{filename}"])
            if digest(data) != change["before"]:
                raise SystemExit(f"ローカル変更を検出しました: {path}")
            lines = data.splitlines(keepends=True)
            for start, end, replacement in reversed(change["edits"]):
                lines[start:end] = [replacement.encode()]
            result = b"".join(lines)
            if digest(result) != change["after"]:
                raise SystemExit(f"差分の検証に失敗しました: {path}")
            pending[path] = result
    device = ROOT / "work/RetroArch/ui/drivers/cocoa/X68Devices.inc"
    source = (ROOT / "changes/X68Devices.inc").read_bytes()
    # Accept the unmodified panel shipped in the first release on upgrades.
    previous_panel = "188d1e487597157ace8b0380771f6201afbbdbdd318977a5945d06f649eb4850"
    if device.exists() and digest(device.read_bytes()) not in {digest(source), previous_panel}:
        raise SystemExit(f"ローカル変更を検出しました: {device}")
    pending[device] = source
    for path, data in pending.items():
        path.write_bytes(data)


if __name__ == "__main__":
    prepare()
