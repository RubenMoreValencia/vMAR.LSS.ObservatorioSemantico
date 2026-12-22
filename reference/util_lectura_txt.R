#' Normalizar texto para consulta semantica del observatorio
#'
#' Limpia caracteres frecuentes en archivos TXT copiados desde la web o desde
#' procesadores de texto. La normalizacion evita que las tildes, comillas,
#' signos invertidos o saltos de linea impidan recuperar evidencia.
#'
#' @param texto Cadena de texto.
#' @return Texto normalizado en ASCII basico, con espacios estandarizados.
#' @export
#'
#' @examples
#' normalizar_texto_observatorio_ds("¡El agua líquida se evapora!")
normalizar_texto_observatorio_ds <- function(texto) {
  texto <- paste(as.character(texto), collapse = "\n")
  texto <- gsub("\r", "", texto, fixed = TRUE)
  texto <- gsub("[\u2018\u2019\u201B]", "'", texto, perl = TRUE)
  texto <- gsub("[\u201C\u201D\u201E]", '"', texto, perl = TRUE)
  texto <- gsub("[\u00A0\t]+", " ", texto, perl = TRUE)

  # Transliteration controlled before iconv. On some systems, iconv with
  # ASCII//TRANSLIT and sub = "" can drop accented letters instead of
  # converting them, for example liquida -> lquida. This manual map keeps
  # useful semantic tokens stable for TXT uploads.
  mapa_origen <- "áàäâÁÀÄÂéèëêÉÈËÊíìïîÍÌÏÎóòöôÓÒÖÔúùüûÚÙÜÛñÑçÇ"
  mapa_destino <- "aaaaAAAAeeeeEEEEiiiiIIIIooooOOOOuuuuUUUUnNcC"
  texto <- chartr(mapa_origen, mapa_destino, texto)

  texto <- iconv(texto, from = "", to = "ASCII//TRANSLIT", sub = " ")
  texto <- gsub("[¡¿]", "", texto, perl = TRUE)
  texto <- gsub("\\s+", " ", texto, perl = TRUE)
  trimws(texto)
}

#' Leer archivo TXT para consulta semantica
#'
#' Lee un archivo de texto plano y lo convierte en una fuente textual unica.
#' Intenta UTF-8 y, si el resultado no es usable, intenta Latin-1.
#'
#' @param path Ruta del archivo TXT.
#' @return Cadena de texto con el contenido del archivo, normalizada para consulta.
#' @export
#'
#' @examples
#' f <- tempfile(fileext = ".txt")
#' writeLines("Texto de prueba", f)
#' leer_txt_observatorio_ds(f)
leer_txt_observatorio_ds <- function(path) {
  if (length(path) != 1L || is.na(path) || !file.exists(path)) {
    stop("La ruta del archivo TXT no existe o no es valida.", call. = FALSE)
  }

  texto <- tryCatch(
    readLines(path, warn = FALSE, encoding = "UTF-8"),
    error = function(e) character(0)
  )

  if (!length(texto) || any(is.na(texto))) {
    texto <- tryCatch(
      readLines(path, warn = FALSE, encoding = "Latin-1"),
      error = function(e) character(0)
    )
  }

  texto <- paste(texto, collapse = "\n")
  texto <- normalizar_texto_observatorio_ds(texto)

  if (!nzchar(texto)) {
    stop("El archivo TXT fue leido, pero no contiene texto util para consulta.", call. = FALSE)
  }

  texto
}
