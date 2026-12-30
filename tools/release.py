"""Writes firmware/latest.json, which tells the buses what there is. Run it after new files are put in firmware/.
Usage: python tools/release.py tested 1.4.0   or   python tools/release.py beta 1.5.0-beta.4
Nothing reaches a bus before this list is on the branch main."""
import hashlib, json, pathlib, sys
root = pathlib.Path(__file__).resolve().parent.parent
kind, version = sys.argv[1:]
if kind not in ("tested", "beta") or (kind == "tested" and "-" in version):
    sys.exit("tested or beta, and a tested version has no -beta in its name")
name = f"tinybus-{version}.ota.bin"
file = next((f for f in (root / "firmware" / "beta" / name, root / "firmware" / "older" / name) if f.exists()), None)
if not file:
    sys.exit(f"{name} is not in firmware/beta or firmware/older")
data = file.read_bytes()
# The version stands inside the file too. A file under the wrong name would be installed again and again
if data[0] != 0xE9 or f"version {version}\0".encode() not in data.replace(b"\n", b"\0"):
    sys.exit(f"{name} is not version {version}")
out = root / "firmware" / "latest.json"
latest = json.loads(out.read_text()) if out.exists() else {}
latest[kind] = {"version": version, "file": file.relative_to(root).as_posix(), "size": len(data), "md5": hashlib.md5(data).hexdigest()}
out.write_text(json.dumps(latest, indent=1) + "\n")
print(out.read_text())
