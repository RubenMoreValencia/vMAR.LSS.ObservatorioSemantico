# Contratos y alcance científico

## Ciclo de vida

Cargue H03 mediante `lss_es_load`, cree el motor con `lss_obs_create` y consulte con `lss_obs_query`. Fuente y pregunta deben ser UTF-8 y no vacías. El resultado posee las unidades PLN, UDTMT, ADTR y expansión. Los accesores entregan vistas válidas hasta `lss_obs_result_free`. Libere resultados y motor antes del bundle H03.

Los intervalos usan bytes UTF-8 del texto original, inicio incluido y fin excluido. Los índices de la API empiezan en cero. `lss_obs_read_txt` elimina BOM UTF-8 y convierte Latin-1 cuando el archivo no es UTF-8 válido y no tiene BOM. Rechaza archivos vacíos o con NUL. El texto devuelto se libera con `lss_obs_text_free`. La detección Latin-1 es una alternativa de lectura y no identifica otras codificaciones.

## Consulta

Se ejecutan PLN, UDTMT, ADTR Textual cuando está dentro de su límite y expansión. Se prefiere un núcleo H08 validado localmente con foco de pregunta e intervalo real. El respaldo puntúa oraciones con solapamiento léxico y bonificaciones del R. Los empates conservan la primera oración. Una oración sin solapamiento se señala como insuficiente. La regla de dominio del respaldo describe una hipótesis y puede contener términos ausentes del texto.

## Evidencia y exportación

JSON usa el esquema identificado por `lss.observatorio.v1`. Incluye respuesta, modo, indicadores, trayectoria, candidatos y evidencia. HTML escapa el contenido proporcionado por el usuario y funciona sin servicios externos. DOT representa relaciones candidatas y marca las no validadas con línea discontinua. Las funciones reciben un FILE abierto por el consumidor y no lo cierran. El consumidor debe verificar también errores al cerrar o vaciar el flujo.

## Interpretación

Los puntajes son heurísticos. La presencia textual y la pertinencia no prueban causalidad ni veracidad. Los candidatos rechazados siguen visibles para auditoría. La selección y la respuesta de este adaptador son una política explícita de C, con diferencias frente a la respuesta completa de ExpansionSemantica en R.

Se admiten hasta 256 tokens para la unidad ADTR H07. Para fuentes mayores se omite esa unidad y se informa `adtr_available=false`. La segmentación en documentos mayores requiere una política adicional. El catálogo incluye las 17 preguntas originales de cuatro dominios. La normalización del respaldo está orientada al español y no garantiza equivalencia Unicode general.

## Integración

La compilación usa las bibliotecas locales. En GCC se permite la advertencia de indentación del ADTR fijado sin convertirla en error, únicamente en sus objetivos locales. No se modifica el repositorio ADTR. Las revisiones científicas y la persistencia de decisiones siguen el contrato de H08.
