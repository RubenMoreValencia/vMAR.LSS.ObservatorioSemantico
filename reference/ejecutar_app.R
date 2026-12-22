#' Ejecutar observatorio semantico DSNeuralRNAS
#'
#' Abre la aplicacion Shiny incluida en el paquete. La aplicacion permite
#' observar el funcionamiento del ecosistema semantico, ejecutar ejemplos
#' guiados, cargar archivos TXT y consultar respuestas semanticas con
#' trazabilidad.
#'
#' @return Ejecuta una aplicacion Shiny de forma interactiva.
#' @export
#'
#' @examples
#' if (interactive()) {
#'   ejecutar_observatorio_semantico_ds()
#' }
ejecutar_observatorio_semantico_ds <- function() {
  app_dir <- system.file("app", package = "ObservatorioSemantico.DSNeuralRNAS")
  if (!nzchar(app_dir)) {
    stop("No se encontro la carpeta inst/app dentro del paquete.", call. = FALSE)
  }
  shiny::runApp(app_dir)
}
