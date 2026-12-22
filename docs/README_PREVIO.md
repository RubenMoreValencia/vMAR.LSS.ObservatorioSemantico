# vMAR.LSS.ObservatorioSemantico · LSS-H09

Candidato 0.1.0-h09 en C23. El Observatorio integra los motores H02–H08 para consultar una fuente, inspeccionar evidencia y propuestas, y exportar resultados. Adapta funciones de ObservatorioSemantico.DSNeuralRNAS y conserva las fuentes R de referencia.

## Directorios

Extraiga la carpeta `vMAR.LSS.ObservatorioSemantico` junto a los proyectos locales ya validados.

~~~text
vMAR_LSS_Proyecto/
  vMAR.LSS/
  vMAR.LSS.ES/
  vMAR.LSS.Lexico/
  vMAR.LSS.PLN/
  vMAR.LSS.UDTMT/
  vMAR.LSS.ADTR.Textual/
  vMAR.LSS.Expansion/
  vMAR.LSS.ObservatorioSemantico/
  vMAR.ADTR/
~~~

ADTR procede del [repositorio oficial](https://github.com/RubenMoreValencia/vMAR.ADTR). H07 fue auditado con la revisión `de009e82e6e8f947df1d2f54fe590f587e407a2e`. Conserve el repositorio ya validado. CMake admite rutas alternativas mediante las variables de los proyectos hermanos y `VMAR_LSS_EXP_SOURCE_DIR`. No se incluyen copias de las dependencias.

## Lion C / macOS

~~~sh
cd /Users/rubenmorevalencia/Desktop/vMAR_LSS_Proyecto/vMAR.LSS.ObservatorioSemantico
cmake -S . -B build-h09 -DCMAKE_BUILD_TYPE=Debug -DCMAKE_C_COMPILER=clang
cmake --build build-h09 --parallel
ctest --test-dir build-h09 --output-on-failure
./build-h09/lss_obs_cli ../vMAR.LSS.ES/resources/es "La evidencia confirma la mejora." "¿Qué confirma la evidencia?" --json
~~~

## Consultar y visualizar

~~~sh
./build-h09/lss_obs_cli --examples
./build-h09/lss_obs_cli ../vMAR.LSS.ES/resources/es --example 1 --html > observatorio.html
open observatorio.html
./build-h09/lss_obs_cli ../vMAR.LSS.ES/resources/es --file consulta.txt "¿Qué evidencia aparece?" --json
./build-h09/lss_obs_cli ../vMAR.LSS.ES/resources/es "La evidencia confirma la mejora." "¿Qué confirma?" --dot > red.dot
~~~

También se admite `--evidence` para exportar las oraciones y sus puntajes en CSV. El HTML es autónomo y puede abrirse localmente. DOT puede visualizarse con Graphviz si está instalado. Los archivos de salida son creados por la redirección de la terminal.

## RStudio

~~~r
setwd("/Users/rubenmorevalencia/Desktop/vMAR_LSS_Proyecto/vMAR.LSS.ObservatorioSemantico")
source("scripts/validar_H09.R", encoding = "UTF-8")
~~~

El oráculo compara las oraciones, los puntajes y el mejor índice de evidencia directa con funciones originales R en ocho casos. No requiere instalar Shiny ni los paquetes R del ecosistema. Consulte el alcance en docs.

## Alcance

El resultado conserva PLN, UDTMT, ADTR Textual y expansión durante su vida útil. La respuesta usa una oración de un candidato nuclear H08 validado y pertinente cuando dispone de intervalo real. En otro caso utiliza la evidencia directa puntuada. Si no hay coincidencia léxica se advierte al usuario. La plantilla de relación del respaldo es una hipótesis heurística.

H07 se omite si la entrada supera 256 tokens y se informa en las métricas. H08 y el respaldo continúan. La interfaz de esta entrega es API C, CLI y exportación HTML. La aplicación Shiny original se conserva como referencia. No se han trasladado sus sesiones interactivas a una aplicación web en C.

La publicación en GitHub queda a cargo del propietario. La aceptación formal de H09 depende de la validación local.
