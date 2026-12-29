"""Build a standalone OpenDeck installer without modifying Elgato's manifest."""
import json
import os
import re
import zipfile
from pathlib import Path

root = Path(__file__).resolve().parents[1]
assets = root / "sdPlugin"
manifest = json.loads((assets / "manifest.json.cmake").read_text())
version = re.search(r"VERSION (\d+\.\d+\.\d+)\.\$\{VERSION_BUILD\}",
                    (root / "CMakeLists.txt").read_text())[1]
manifest["Version"] = version + "." + os.environ.get("GITHUB_RUN_NUMBER", "0")
manifest["OS"] = [{"Platform": "linux", "MinimumVersion": "0"}]
manifest["CodePath"] = manifest["CodePathLin"] = "sdaudioswitch-linux.py"
for field in ("$schema", "CodePathMac", "CodePathWin"):
    del manifest[field]
manifest["Actions"] = [a for a in manifest["Actions"] if "Encoder" not in a]
folder = manifest["UUID"] + ".sdPlugin/"
dist = root / "dist"
dist.mkdir(exist_ok=True)
output = dist / "AudioSwitcher-OpenDeck-Linux.streamDeckPlugin"
with zipfile.ZipFile(output, "w", zipfile.ZIP_DEFLATED) as archive:
    archive.writestr(folder + "manifest.json", json.dumps(manifest, indent=2))
    for file in (root / "opendeck").glob("*"):
        if file.suffix in (".py", ".sh"):
            archive.write(file, folder + file.name)
    for file in [*assets.glob("*.png"), assets / "propertyinspector/index.html"]:
        archive.write(file, folder + file.relative_to(assets).as_posix())
    archive.write(root / "LICENSE", folder + "LICENSE")
    archive.write(root / "art/fontawesome/LICENSE.txt", folder + "FontAwesome-LICENSE.txt")
print(output)
