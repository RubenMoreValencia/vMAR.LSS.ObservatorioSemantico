#' Catalogo de ejemplos del observatorio semantico
#'
#' Devuelve fuentes y preguntas de ejemplo para demostrar el funcionamiento
#' del ecosistema en dominios de educacion, ambiente y gestion.
#'
#' @return Lista con ejemplos por dominio.
#' @export
#'
#' @examples
#' ejemplos <- ejemplos_observatorio_semantico_ds()
#' names(ejemplos)
ejemplos_observatorio_semantico_ds <- function() {
  list(
    Educacion = list(
      fuente = paste(
        "Dormir bien ayuda a mejorar la concentracion durante las actividades escolares.",
        "Leer textos breves todos los dias fortalece el vocabulario y mejora la comprension lectora.",
        "Una alimentacion saludable aporta energia para realizar las tareas escolares.",
        "Cuando los estudiantes organizan sus horarios de estudio, pueden reducir el cansancio y mejorar su rendimiento academico.",
        sep = "\n"
      ),
      preguntas = c(
        "Que evidencia confirma que dormir bien mejora la concentracion?",
        "Que evidencia confirma que leer textos breves fortalece el vocabulario?",
        "Que evidencia confirma que una alimentacion saludable aporta energia?",
        "Que evidencia muestra que organizar horarios mejora el rendimiento academico?"
      )
    ),
    Ambiente = list(
      fuente = paste(
        "La lluvia moderada favorece la humedad del suelo y ayuda al crecimiento de la vegetacion.",
        "Cuando el suelo pierde cobertura vegetal, aumenta la erosion y disminuye su capacidad para retener agua.",
        "La presencia de arboles contribuye a regular la temperatura local y protege a las especies pequenas.",
        "Ademas, la conservacion de zonas verdes mejora la calidad ambiental y fortalece el equilibrio del ecosistema.",
        sep = "\n"
      ),
      preguntas = c(
        "Que evidencia confirma que la lluvia favorece la humedad del suelo?",
        "Que evidencia muestra que la perdida de cobertura vegetal aumenta la erosion?",
        "Que evidencia confirma que los arboles regulan la temperatura local?",
        "Que evidencia confirma que conservar zonas verdes mejora la calidad ambiental?"
      )
    ),
    Gestion = list(
      fuente = paste(
        "El control oportuno permite detectar errores antes de que afecten el proceso.",
        "Cuando una organizacion identifica riesgos a tiempo, puede reducir perdidas y mejorar la toma de decisiones.",
        "La revision periodica de indicadores ayuda a reconocer desviaciones y fortalece la gestion operativa.",
        "Ademas, aplicar acciones correctivas contribuye a mejorar la calidad del servicio y aumenta la confianza de los usuarios.",
        sep = "\n"
      ),
      preguntas = c(
        "Que evidencia confirma que el control oportuno permite detectar errores?",
        "Que evidencia muestra que identificar riesgos reduce perdidas?",
        "Que evidencia confirma que revisar indicadores fortalece la gestion operativa?",
        "Que evidencia confirma que aplicar acciones correctivas mejora la calidad del servicio?"
      )
    ),
    CicloAgua = list(
      fuente = paste(
        "Existen muchas maneras en que el agua se desplaza entre diferentes cuerpos de agua.",
        "El agua liquida se evapora convirtiendose en vapor de agua, se transporta a traves de la atmosfera, se condensa para formar nubes y regresa a la superficie en forma de precipitacion, como lluvia o nieve.",
        "El agua puede fluir por la tierra, penetrar en el suelo, ser absorbida por las plantas y volver a la atmosfera.",
        "Incluso puede regresar a la atmosfera desde el hielo o la nieve solidos, sin pasar por la fase liquida.",
        sep = "\n"
      ),
      preguntas = c(
        "Que evidencia confirma que el agua liquida se evapora?",
        "Que evidencia muestra que el vapor de agua forma nubes?",
        "Que evidencia confirma que el agua regresa a la superficie como precipitacion?",
        "Que evidencia muestra que el agua puede penetrar en el suelo?",
        "Que evidencia confirma que el agua puede volver a la atmosfera desde hielo o nieve?"
      )
    )
  )
}
