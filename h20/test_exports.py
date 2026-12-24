import json
import pathlib
import subprocess
import sys
import tempfile

exe, resources, corpus = sys.argv[1:]
with tempfile.TemporaryDirectory() as tmp:
    root = pathlib.Path(tmp)
    obs, integrated = root / "obs", root / "integrated"
    obs.mkdir()
    integrated.mkdir()
    subprocess.run([exe, resources, corpus, str(obs), str(integrated)], check=True,
                   stdout=subprocess.DEVNULL)
    import csv
    with open(corpus, encoding="utf-8", newline="") as f:
        rows = list(csv.DictReader(f, delimiter="\t"))
    for row in rows:
        data = json.loads((integrated / (row["case"] + ".json")).read_text(encoding="utf-8"))
        assert data["schema"] == "lss.h20.integrated.v1"
        assert (data["document"], data["language"], data["revision"], data["source"]) == (
            row["doc"], row["lang"], int(row["revision"]), row["source"])
        for sig in data["signatures"]:
            assert 0 <= sig["start"] <= sig["end"] <= len(row["source"].encode("utf-8"))
        if row["lang"] == "es":
            json.loads((obs / (row["case"] + ".json")).read_text(encoding="utf-8"))
