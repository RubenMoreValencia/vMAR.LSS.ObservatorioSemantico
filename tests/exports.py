import json, subprocess, sys
cli, resources = sys.argv[1:]
def run(source, question, mode):
    return subprocess.check_output([cli, resources, source, question, mode], encoding="utf-8")
j = json.loads(run("La evidencia confirma la mejora.", "¿Qué confirma la evidencia?", "--json"))
assert j["schema"] == "lss.observatorio.v1" and j["metrics"]["adtr_available"]
assert j["mode"] == "semantic" and j["candidates"][0]["validation"] == "validada_localmente"
assert sum(e["selected"] for e in j["evidence"]) == 1
html = run("<script>alert(1)</script> & texto.", "<b>texto</b>", "--html")
assert "<script>" not in html and "&lt;script&gt;" in html and "&amp;" in html
dot = run("La evidencia confirma la mejora.", "¿Qué confirma?", "--dot")
assert dot.startswith("digraph LSS") and '"evidencia" -> "mejora"' in dot
assert json.loads(run("Un texto sencillo.", "texto", "--json"))["mode"] == "direct"
print("LSS-H09 exportaciones PASS")
import tempfile, pathlib
examples = subprocess.check_output([cli, "--examples"], encoding="utf-8").splitlines()
assert len(examples) == 18
sample = json.loads(subprocess.check_output([cli, resources, "--example", "1"], encoding="utf-8"))
assert sample["schema"] == "lss.observatorio.v1"
with tempfile.TemporaryDirectory() as d:
    p = pathlib.Path(d) / "consulta.txt"
    p.write_bytes(b"\xef\xbb\xbfEl agua evapora.")
    result = json.loads(subprocess.check_output([cli, resources, "--file", str(p), "Que evapora el agua?"], encoding="utf-8"))
    assert result["evidence"][0]["text"] == "El agua evapora."
    p.write_bytes("La lluvia aumenta la humedad.".encode("latin-1") + b"\xf1")
    run2 = subprocess.run([cli, resources, "--file", str(p), "Que ocurre con lluvia?"], capture_output=True, text=True)
    assert run2.returncode == 0 and "Latin-1" in run2.stderr
    p.write_bytes(b"abc\x00def")
    assert subprocess.run([cli, resources, "--file", str(p), "texto"], capture_output=True).returncode != 0
