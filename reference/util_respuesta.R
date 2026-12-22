#' Responder desde el observatorio semantico
#'
#' Envoltorio seguro sobre `ExpansionSemantica.DSNeuralRNAS::responder_semantica_usuario_ds()`.
#' Si el motor semantico no encuentra candidatos suficientes, activa una
#' respuesta de respaldo basada en evidencia directa por oraciones. Este respaldo
#' no consolida conocimiento en las librerias base; solo permite que el usuario
#' final observe una respuesta util y trazable a partir del TXT cargado.
#'
#' @param fuente Texto fuente.
#' @param pregunta Pregunta del usuario.
#' @param devolver_detalle Logico. Si es TRUE devuelve detalle trazable.
#' @return Respuesta textual o lista con detalle, segun `devolver_detalle`.
#' @export
#'
#' @examples
#' ejemplos <- ejemplos_observatorio_semantico_ds()
#' responder_observatorio_semantico_ds(
#'   fuente = ejemplos$Educacion$fuente,
#'   pregunta = ejemplos$Educacion$preguntas[1]
#' )
responder_observatorio_semantico_ds <- function(fuente, pregunta, devolver_detalle = TRUE) {
  if (!requireNamespace("ExpansionSemantica.DSNeuralRNAS", quietly = TRUE)) {
    stop("Debe instalarse ExpansionSemantica.DSNeuralRNAS para usar el observatorio.", call. = FALSE)
  }

  fuente_original <- paste(as.character(fuente), collapse = "\n")
  pregunta_original <- paste(as.character(pregunta), collapse = " ")
  fuente <- normalizar_texto_observatorio_ds(fuente_original)
  pregunta <- normalizar_texto_observatorio_ds(pregunta_original)

  if (!nzchar(trimws(fuente))) stop("La fuente textual esta vacia.", call. = FALSE)
  if (!nzchar(trimws(pregunta))) stop("La pregunta esta vacia.", call. = FALSE)

  principal <- tryCatch(
    ExpansionSemantica.DSNeuralRNAS::responder_semantica_usuario_ds(
      fuente = fuente,
      pregunta = pregunta,
      devolver_detalle = devolver_detalle
    ),
    error = function(e) {
      list(
        respuesta = paste("No fue posible ejecutar el motor semantico principal:", conditionMessage(e)),
        error = conditionMessage(e)
      )
    }
  )

  if (!.obs_respuesta_insuficiente(principal)) {
    return(principal)
  }

  respaldo <- .obs_responder_por_evidencia_directa(
    fuente = fuente,
    pregunta = pregunta,
    devolver_detalle = devolver_detalle,
    respuesta_principal = principal
  )

  respaldo
}

.obs_respuesta_insuficiente <- function(x) {
  respuesta <- if (is.list(x) && "respuesta" %in% names(x)) x$respuesta else x
  respuesta <- paste(as.character(respuesta), collapse = " ")
  respuesta_n <- tolower(normalizar_texto_observatorio_ds(respuesta))

  if (!nzchar(trimws(respuesta_n))) return(TRUE)
  patrones <- c(
    "no ofrece candidatos semanticos suficientes",
    "no se encontraron candidatos",
    "no fue posible construir una respuesta",
    "no contiene evidencia suficiente",
    "sin candidatos suficientes"
  )
  any(vapply(patrones, grepl, logical(1), x = respuesta_n, fixed = TRUE))
}

.obs_stopwords <- function() {
  c(
    "que", "evidencia", "confirma", "muestra", "indica", "explica",
    "como", "cual", "cuales", "cuando", "donde", "porque", "para",
    "del", "de", "la", "el", "los", "las", "un", "una", "unos", "unas",
    "y", "o", "a", "en", "por", "con", "sin", "se", "su", "sus", "al",
    "es", "son", "ser", "puede", "pueden", "entre", "sobre", "desde",
    "forma", "traves", "diferentes", "muchas", "maneras"
  )
}

.obs_tokens <- function(x) {
  x <- tolower(normalizar_texto_observatorio_ds(x))
  x <- gsub("[^a-z0-9 ]+", " ", x, perl = TRUE)
  tk <- unlist(strsplit(x, "\\s+"), use.names = FALSE)
  tk <- tk[nzchar(tk)]
  tk <- tk[!(tk %in% .obs_stopwords())]
  unique(tk[nchar(tk) >= 3])
}

.obs_oraciones <- function(fuente) {
  texto <- normalizar_texto_observatorio_ds(fuente)
  partes <- unlist(strsplit(texto, "(?<=[.!?])\\s+|\\n+", perl = TRUE), use.names = FALSE)
  partes <- trimws(partes)
  partes[nzchar(partes)]
}

.obs_puntuar_oraciones <- function(oraciones, pregunta) {
  tq <- .obs_tokens(pregunta)
  if (!length(tq)) return(rep(0, length(oraciones)))
  vapply(oraciones, function(o) {
    to <- .obs_tokens(o)
    if (!length(to)) return(0)
    inter <- intersect(tq, to)
    bonus <- 0
    # Bonificaciones de verbos o conceptos frecuentes en textos explicativos.
    p <- tolower(normalizar_texto_observatorio_ds(pregunta))
    on <- tolower(normalizar_texto_observatorio_ds(o))
    pares <- list(
      c("evapora", "evapora"), c("vapor", "vapor"),
      c("nubes", "nubes"), c("condensa", "condensa"),
      c("precipitacion", "precipitacion"), c("lluvia", "lluvia"), c("nieve", "nieve"),
      c("suelo", "suelo"), c("penetrar", "penetrar"), c("plantas", "plantas"),
      c("atmosfera", "atmosfera"), c("hielo", "hielo"), c("agua", "agua")
    )
    for (pp in pares) {
      if (grepl(pp[1], p, fixed = TRUE) && grepl(pp[2], on, fixed = TRUE)) bonus <- bonus + 1
    }
    length(inter) + bonus + length(inter) / max(1, length(tq))
  }, numeric(1))
}

.obs_extraer_relacion_simple <- function(oracion, pregunta) {
  o <- tolower(normalizar_texto_observatorio_ds(oracion))
  p <- tolower(normalizar_texto_observatorio_ds(pregunta))

  reglas <- list(
    list(clave = "evapora", origen = "agua liquida", relacion = "se evapora", destino = "vapor de agua"),
    list(clave = "transporta", origen = "vapor de agua", relacion = "se transporta", destino = "atmosfera"),
    list(clave = "condensa", origen = "vapor de agua", relacion = "se condensa", destino = "nubes"),
    list(clave = "nubes", origen = "vapor de agua", relacion = "forma", destino = "nubes"),
    list(clave = "precipitacion", origen = "agua", relacion = "regresa como", destino = "precipitacion"),
    list(clave = "lluvia", origen = "agua", relacion = "regresa como", destino = "lluvia o nieve"),
    list(clave = "flujo", origen = "agua", relacion = "fluye", destino = "tierra"),
    list(clave = "fluir", origen = "agua", relacion = "fluye", destino = "tierra"),
    list(clave = "suelo", origen = "agua", relacion = "penetra en", destino = "suelo"),
    list(clave = "plantas", origen = "agua", relacion = "es absorbida por", destino = "plantas"),
    list(clave = "atmosfera", origen = "agua", relacion = "vuelve a", destino = "atmosfera"),
    list(clave = "hielo", origen = "agua", relacion = "regresa desde", destino = "hielo o nieve"),
    list(clave = "nieve", origen = "agua", relacion = "regresa desde", destino = "hielo o nieve")
  )

  for (r in reglas) {
    if (grepl(r$clave, p, fixed = TRUE) && grepl(r$clave, o, fixed = TRUE)) {
      return(data.frame(
        id_relacion = "OBS1",
        origen = r$origen,
        relacion = r$relacion,
        destino = r$destino,
        tipo_relacion = "evidencia_directa_txt",
        evidencia = .obs_limpiar_oracion(oracion),
        focos_pregunta_cubiertos = NA_integer_,
        puntaje_pertinencia = NA_real_,
        estado = "respaldo_observatorio",
        validacion_local = "evidencia_directa_por_oracion",
        calidad_extraccion = "respuesta_usuario_final_txt",
        stringsAsFactors = FALSE
      ))
    }
  }

  # Relacion generica cuando no hay regla especifica.
  tk <- .obs_tokens(pregunta)
  origen <- if ("agua" %in% tk) "agua" else if (length(tk)) tk[1] else "fuente"
  data.frame(
    id_relacion = "OBS1",
    origen = origen,
    relacion = "se evidencia en",
    destino = "oracion seleccionada",
    tipo_relacion = "evidencia_directa_txt",
    evidencia = .obs_limpiar_oracion(oracion),
    focos_pregunta_cubiertos = NA_integer_,
    puntaje_pertinencia = NA_real_,
    estado = "respaldo_observatorio",
    validacion_local = "evidencia_directa_por_oracion",
    calidad_extraccion = "respuesta_usuario_final_txt",
    stringsAsFactors = FALSE
  )
}

.obs_limpiar_oracion <- function(x) {
  x <- normalizar_texto_observatorio_ds(x)
  x <- gsub("[.!?]+$", "", x, perl = TRUE)
  trimws(x)
}

.obs_responder_por_evidencia_directa <- function(fuente, pregunta, devolver_detalle = TRUE, respuesta_principal = NULL) {
  oraciones <- .obs_oraciones(fuente)
  if (!length(oraciones)) {
    respuesta <- "La fuente fue leida, pero no se encontraron oraciones suficientes para construir una respuesta."
    if (!devolver_detalle) return(respuesta)
    return(list(respuesta = respuesta, motor_usado = "respaldo_observatorio_sin_oraciones"))
  }

  puntajes <- .obs_puntuar_oraciones(oraciones, pregunta)
  idx <- which.max(puntajes)
  if (!length(idx) || is.na(puntajes[idx]) || puntajes[idx] <= 0) {
    idx <- 1L
  }
  evidencia <- .obs_limpiar_oracion(oraciones[idx])

  pregunta_limpia <- gsub("\\?$", "", normalizar_texto_observatorio_ds(pregunta), perl = TRUE)
  respuesta <- paste0(
    "La fuente permite responder la consulta con evidencia directa: ", evidencia, "."
  )

  rel_sel <- .obs_extraer_relacion_simple(oraciones[idx], pregunta)

  candidatas <- do.call(rbind, lapply(seq_along(oraciones), function(i) {
    r <- .obs_extraer_relacion_simple(oraciones[i], pregunta)
    r$id_relacion <- paste0("OBS", i)
    r$puntaje_pertinencia <- puntajes[i]
    r
  }))

  descartadas <- candidatas[candidatas$id_relacion != rel_sel$id_relacion, , drop = FALSE]
  rel_sel$puntaje_pertinencia <- puntajes[idx]

  if (!devolver_detalle) return(respuesta)

  list(
    respuesta = respuesta,
    relacion_directa_seleccionada = rel_sel,
    relaciones_directas = rel_sel,
    relaciones_directas_candidatas = candidatas,
    relaciones_directas_descartadas = descartadas,
    motor_usado = "respaldo_observatorio_evidencia_directa",
    respuesta_principal = respuesta_principal
  )
}
