"""Python consumer of the native LSS command-line interface. See README."""
from pathlib import Path
import argparse
import csv
import io
import json
import os
import subprocess
import sys

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
CONFIG = json.loads((HERE / "config.json").read_text(encoding="utf-8"))
BUILD = ROOT / ".build-python"

def build(*, adtr=None, prefix=None, compiler=None):
    """Configure and build using sibling repositories. No network or publication."""
    if CONFIG["module"] == "distribucion":
        raise ValueError("Use validate() for the distribution workflow")
    siblings = ROOT.parent
    mapping = {
        "VMAR_LSS_SOURCE_DIR": "vMAR.LSS",
        "VMAR_LSS_ES_SOURCE_DIR": "vMAR.LSS.ES",
        "VMAR_LSS_LEXICO_SOURCE_DIR": "vMAR.LSS.Lexico",
        "VMAR_LSS_PLN_SOURCE_DIR": "vMAR.LSS.PLN",
        "VMAR_LSS_UDTMT_SOURCE_DIR": "vMAR.LSS.UDTMT",
        "VMAR_LSS_ATX_SOURCE_DIR": "vMAR.LSS.ADTR.Textual",
        "VMAR_LSS_EXP_SOURCE_DIR": "vMAR.LSS.Expansion",
        "VMAR_LSS_MLNG_SOURCE_DIR": "vMAR.LSS.Multilingue",
        "LSS_EN_SOURCE": "vMAR.LSS.EN",
    }
    cmd = ["cmake", "-S", str(HERE), "-B", str(BUILD),
           "-DCMAKE_BUILD_TYPE=Release", "-DBUILD_TESTING=OFF",
           "-DCMAKE_POSITION_INDEPENDENT_CODE=ON"]
    cmd.extend(f"-D{k}={siblings / v}" for k,v in mapping.items())
    cmd.append(f"-DVMAR_ADTR_SOURCE_DIR={Path(adtr).resolve() if adtr else siblings / 'vMAR.ADTR'}")
    if prefix:
        cmd.append(f"-DVMAR_PREFIX={Path(prefix).resolve()}")
    if compiler:
        cmd.append(f"-DCMAKE_C_COMPILER={compiler}")
    subprocess.run(cmd, check=True)
    subprocess.run(["cmake", "--build", str(BUILD), "--target", CONFIG["target"], "--parallel"], check=True)
    return BUILD / "bin" / CONFIG["target"]

def run(*args, executable=None):
    """Call the native interface with its documented arguments; return stdout."""
    exe = Path(executable) if executable else BUILD / "bin" / CONFIG["target"]
    if not exe.is_file():
        raise FileNotFoundError(f"{exe}: run the build command first")
    return subprocess.run([str(exe), *map(str,args)], check=True, capture_output=True,
                          text=True, encoding="utf-8").stdout

def analyze(*args, **kwargs):
    """Return JSON, CSV rows or raw text according to the native output."""
    raw = run(*args, **kwargs)
    try:
        return json.loads(raw)
    except json.JSONDecodeError:
        return list(csv.DictReader(io.StringIO(raw)))

def main():
    parser = argparse.ArgumentParser()
    sub = parser.add_subparsers(dest="action", required=True)
    b = sub.add_parser("build")
    b.add_argument("--adtr"); b.add_argument("--prefix"); b.add_argument("--compiler")
    r = sub.add_parser("run")
    r.add_argument("args", nargs=argparse.REMAINDER)
    a = parser.parse_args()
    if a.action == "build":
        print(build(adtr=a.adtr,prefix=a.prefix,compiler=a.compiler))
    else:
        args = a.args[1:] if a.args[:1] == ["--"] else a.args
        print(run(*args), end="")

if __name__ == "__main__":
    main()
