"""Compare diagnostic probes using MSVC and repository sources."""
from pathlib import Path
import subprocess
import tempfile
from compare import build, root

if __name__ == "__main__":
    (root/".pio").mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=root/".pio") as tmp:
        for rev in ("557da1a", "734c5fb", "21abc8a"):
            exe = build(rev, Path(tmp)/rev, "audit.cpp")
            log = subprocess.check_output([exe], text=True)
            print("Revision",rev,flush=True)
            print(log,flush=True)
