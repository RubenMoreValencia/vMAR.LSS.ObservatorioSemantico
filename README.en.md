# vMAR.LSS.ObservatorioSemantico

[Español](README.md) · [English](README.en.md)

## Purpose

Queries evidence and exports results.

## Flow

```mermaid
flowchart TD
  n0["Source and question"]
  n1["query"]
  n2["JSON, HTML, DOT"]
  n0 --> n1 --> n2
```

## Dependencies

- [vMAR.LSS.Expansion](https://github.com/RubenMoreValencia/vMAR.LSS.Expansion)

Place LSS repositories in sibling directories with the names shown. Transitive dependencies are required. External revisions are pinned in the existing contracts and lock files. Record LSS commits after publication.

## Python

Requires Python 3.10+, CMake 3.21+ and a C23 compiler. The interface runs the C engine without additional Python packages. Run from the project root.

```bash
python3 python/vmar_lss_observatorio.py build --adtr /absolute/path/to/vMAR.ADTR
python3 python/vmar_lss_observatorio.py run -- "../vMAR.LSS.ES/resources/es" 'La evidencia confirma la mejora.' '¿Qué evidencia hay?'
```

```python
from vmar_lss_observatorio import analyze
result = analyze('../vMAR.LSS.ES/resources/es', 'La evidencia confirma la mejora.', '¿Qué evidencia hay?')
```

From the project root, run examples with PYTHONPATH=python to enable imports.

## Validation and publication

See RELEASE_ID.json for historical status and docs/VALIDACION_PUBLICACION.md for current checks. Preserve contracts and R references. Publish this directory as the repository root. The owner manages commits and publication.
