# Comparacion del respaldo de evidencia con las funciones R originales.
stopifnot(file.exists("reference/util_respuesta.R"))
source("reference/util_lectura_txt.R", encoding = "UTF-8")
source("reference/util_respuesta.R", encoding = "UTF-8")
cli <- "./build-h09/lss_obs_cli"
recursos <- "../vMAR.LSS.ES/resources/es"
stopifnot(file.exists(cli), dir.exists(recursos))
ejecutar <- function(texto, pregunta) {
  salida <- tempfile(fileext = ".csv")
  on.exit(unlink(salida))
  estado <- system2(cli, c(shQuote(recursos), shQuote(texto), shQuote(pregunta), "--evidence"), stdout = salida)
  if (estado != 0L) stop("El ejecutable termino con codigo ", estado)
  read.csv(salida, encoding = "UTF-8", stringsAsFactors = FALSE, check.names = FALSE)
}
casos <- list(
  c("El agua liquida se evapora. El vapor forma nubes.", "¿Que evidencia muestra que el agua se evapora?"),
  c("El vapor se condensa. Las nubes contienen vapor.", "¿Como se forman las nubes?"),
  c("La lluvia penetra en el suelo. Las plantas absorben agua.", "¿Como penetra el agua en el suelo?"),
  c("El control detecta errores. La revision reduce riesgos.", "¿Que reduce la revision?"),
  c("La evidencia confirma la mejora.", "¿Que confirma la evidencia?"),
  c("Un texto sencillo. Otro texto.", "Otro texto"),
  c("La memoria conserva el aprendizaje.", "¿Que conserva la memoria?"),
  c("La lluvia favorece el suelo. El hielo regresa.", "¿Que ocurre con la lluvia?")
)
for (i in seq_along(casos)) {
  texto <- casos[[i]][1]; pregunta <- casos[[i]][2]
  oraciones <- .obs_oraciones(texto)
  referencia <- .obs_puntuar_oraciones(oraciones, pregunta)
  c <- ejecutar(texto, pregunta)
  stopifnot(nrow(c) == length(referencia), all(abs(c$score - referencia) < 1e-6))
  normal_c <- vapply(c$text, normalizar_texto_observatorio_ds, character(1))
  stopifnot(identical(unname(normal_c), unname(oraciones)))
  stopifnot(sum(c$selected) == 1L, sum(c$direct_best) == 1L,
    which(c$direct_best == 1L) == which.max(referencia))
  cat("Caso", i, "| evidencia y puntaje PASS\n")
}
cat("LSS-H09 R–C observatorio PASS:", length(casos), "casos de evidencia directa\n")
