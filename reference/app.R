library(shiny)

opciones <- ObservatorioSemantico.DSNeuralRNAS::ejemplos_observatorio_semantico_ds()

.obs_escape_html <- function(x) {
  x <- as.character(x)
  x <- gsub("&", "&amp;", x, fixed = TRUE)
  x <- gsub("<", "&lt;", x, fixed = TRUE)
  x <- gsub(">", "&gt;", x, fixed = TRUE)
  x
}

.obs_tabla_html <- function(df, n = 30, tipo = "candidatas") {
  if (is.null(df) || !is.data.frame(df) || nrow(df) == 0L) {
    return(HTML("<div class='empty-box'>Sin registros para mostrar.</div>"))
  }
  df <- utils::head(df, n)
  cols <- intersect(
    c("id_relacion", "origen", "relacion", "destino", "tipo_relacion", "evidencia",
      "focos_pregunta_cubiertos", "puntaje_pertinencia", "puntaje_usuario_final",
      "estado_acoplamiento", "validacion_local"),
    names(df)
  )
  if (!length(cols)) cols <- names(df)
  df <- df[, cols, drop = FALSE]

  cab <- paste0("<th>", .obs_escape_html(names(df)), "</th>", collapse = "")
  filas <- vapply(seq_len(nrow(df)), function(i) {
    tr_class <- tipo
    if ("puntaje_usuario_final" %in% names(df)) {
      p <- suppressWarnings(as.numeric(df$puntaje_usuario_final[i]))
      if (!is.na(p) && p >= 8) tr_class <- paste(tr_class, "puntaje-alto")
      if (!is.na(p) && p > 0 && p < 4) tr_class <- paste(tr_class, "puntaje-bajo")
    }
    if ("tipo_relacion" %in% names(df)) {
      tp <- as.character(df$tipo_relacion[i])
      if (grepl("apoyo", tp, fixed = TRUE)) tr_class <- paste(tr_class, "apoyo")
    }
    tds <- vapply(df[i, , drop = FALSE], function(v) {
      val <- .obs_escape_html(v)
      paste0("<td>", val, "</td>")
    }, character(1))
    paste0("<tr class='", tr_class, "'>", paste(tds, collapse = ""), "</tr>")
  }, character(1))
  HTML(paste0(
    "<div class='tabla-scroll'><table class='tabla-analisis'><thead><tr>", cab,
    "</tr></thead><tbody>", paste(filas, collapse = ""), "</tbody></table></div>"
  ))
}

.obs_resumen_detalle <- function(d) {
  if (is.null(d) || !is.list(d)) return(NULL)
  rel <- d$relacion_directa_seleccionada
  n_cand <- if (is.data.frame(d$relaciones_directas_candidatas)) nrow(d$relaciones_directas_candidatas) else 0L
  n_desc <- if (is.data.frame(d$relaciones_directas_descartadas)) nrow(d$relaciones_directas_descartadas) else 0L
  motor <- if ("motor_usado" %in% names(d)) d$motor_usado else "motor_semantico_principal"
  nucleo <- "Sin relacion seleccionada"
  if (is.data.frame(rel) && nrow(rel) > 0L) {
    nucleo <- paste(rel$origen[1], "--", rel$relacion[1], "-->", rel$destino[1])
  }
  data.frame(
    indicador = c("Motor usado", "Relacion nuclear", "Candidatas detectadas", "Descartadas para la pregunta"),
    valor = c(motor, nucleo, n_cand, n_desc),
    stringsAsFactors = FALSE
  )
}

.obs_respuesta_card <- function(texto, subtitulo = "Respuesta final") {
  if (is.null(texto) || !nzchar(trimws(texto))) texto <- "Aun no hay respuesta generada."
  HTML(paste0(
    "<div class='respuesta-card'>",
    "<div class='respuesta-title'>", .obs_escape_html(subtitulo), "</div>",
    "<div class='respuesta-text'>", .obs_escape_html(texto), "</div>",
    "</div>"
  ))
}

ui <- fluidPage(
  tags$head(
    tags$style(HTML("\n
      body { background: #f4f7f8; color: #1c2833; }
      .container-fluid { max-width: 1480px; }
      .main-title { color: #14324a; font-weight: 800; margin-bottom: 0; }
      .subtitle { color: #607d8b; margin-top: 2px; margin-bottom: 16px; }
      .navbar, .tabbable > .nav-tabs { margin-bottom: 12px; }
      .nav-tabs > li > a { font-weight: 600; color: #24485f; }
      .well { background-color: #ffffff; border-radius: 14px; border: 1px solid #dfe8eb; box-shadow: 0 1px 2px rgba(0,0,0,0.04); }
      .sidebar-panel { background: #ffffff; border: 1px solid #dfe8eb; border-radius: 14px; padding: 14px; max-height: calc(100vh - 160px); overflow-y: auto; }
      .content-panel { background: #ffffff; border: 1px solid #e1e8eb; border-radius: 14px; padding: 16px; }
      .titulo { color: #163a54; font-weight: 800; }
      .nota { color: #4a4a4a; font-size: 14px; }
      .micro { font-size: 12px; color: #5f6f77; }
      .scroll-text { max-height: 320px; overflow-y: auto; white-space: pre-wrap; background: #fbfcfd; border: 1px solid #dce6ea; border-radius: 10px; padding: 12px; font-size: 13px; line-height: 1.45; }
      .respuesta-card { background: #eaf6f2; border-left: 7px solid #3f8f7f; border-radius: 14px; padding: 16px 18px; margin: 10px 0 16px 0; box-shadow: 0 1px 4px rgba(0,0,0,0.06); }
      .respuesta-title { color: #1f5e52; font-weight: 800; font-size: 15px; margin-bottom: 8px; }
      .respuesta-text { color: #17202a; font-size: 18px; line-height: 1.55; font-weight: 520; }
      .resumen-card { background: #fff7e6; border-left: 6px solid #e0a93a; border-radius: 12px; padding: 12px; margin-bottom: 12px; }
      .info-card { background: #eef5fb; border-left: 6px solid #5c9bd6; border-radius: 12px; padding: 12px; margin-bottom: 12px; }
      .empty-box { background: #f7f7f7; border: 1px dashed #c5c5c5; border-radius: 8px; padding: 10px; font-size: 12px; color: #777; }
      .tabla-scroll { overflow-x: auto; max-height: 330px; overflow-y: auto; border: 1px solid #e0e6e8; border-radius: 10px; margin-bottom: 15px; }
      table.tabla-analisis { width: 100%; border-collapse: collapse; font-size: 11px; background: white; }
      table.tabla-analisis th { position: sticky; top: 0; background: #1f4e67; color: white; padding: 6px; border: 1px solid #d6e1e5; z-index: 1; }
      table.tabla-analisis td { padding: 5px 7px; border: 1px solid #e0e6e8; vertical-align: top; }
      table.tabla-analisis tr.seleccionada { background: #e7f5e8; }
      table.tabla-analisis tr.candidatas { background: #f7fbff; }
      table.tabla-analisis tr.descartadas { background: #fff9e8; }
      table.tabla-analisis tr.apoyo { background: #f4efff; }
      table.tabla-analisis tr.puntaje-alto { box-shadow: inset 5px 0 0 #37a169; }
      table.tabla-analisis tr.puntaje-bajo { box-shadow: inset 5px 0 0 #d69e2e; }
      .legend { display: flex; flex-wrap: wrap; gap: 8px; margin: 8px 0 14px 0; }
      .legend span { padding: 5px 9px; border-radius: 999px; font-size: 12px; border: 1px solid #d9e2e6; }
      .l-sel { background: #e7f5e8; }
      .l-can { background: #f7fbff; }
      .l-des { background: #fff9e8; }
      .l-apo { background: #f4efff; }
      .btn-primary { background-color: #246b86; border-color: #246b86; }
      .btn-warning { background-color: #d69e2e; border-color: #d69e2e; color: white; }
      textarea.form-control { font-size: 13px; line-height: 1.35; }
    "))
  ),
  h2("Observatorio Semantico DSNeuralRNAS", class = "main-title"),
  div("Consulta, trazabilidad y expansion semantica controlada", class = "subtitle"),
  tabsetPanel(
    tabPanel(
      "Inicio",
      div(class = "content-panel",
        h3("Proposito", class = "titulo"),
        p("Esta aplicacion permite observar y evaluar el ecosistema semantico DSNeuralRNAS desde una interfaz para usuario final y evaluador tecnico."),
        p("El observatorio no modifica automaticamente las bases formales. Su funcion es responder, explicar, trazar y preparar candidatos para revision."),
        div(class = "info-card",
          strong("Flujo funcional: "),
          tags$pre("fuente textual + pregunta\n-> respuesta semantica final\n-> relacion directa seleccionada\n-> relaciones candidatas\n-> relaciones descartadas\n-> expansion semantica candidata\n-> actualizacion controlada")
        ),
        div(class = "legend",
          span(class = "l-sel", "Verde: relacion usada"),
          span(class = "l-can", "Azul: candidata"),
          span(class = "l-des", "Amarillo: descartada"),
          span(class = "l-apo", "Violeta: apoyo"),
          span("Borde verde: puntaje alto")
        )
      )
    ),
    tabPanel(
      "Ecosistema",
      div(class = "content-panel",
        h3("Librerias del ecosistema", class = "titulo"),
        uiOutput("tabla_ecosistema"),
        tags$hr(),
        h4("Regla de seguridad semantica"),
        p("El nuevo conocimiento no se consolida de forma automatica. Primero se detecta como candidato, luego se valida localmente, se prepara un paquete de integracion, se revisa y se prueba antes de incorporarse.")
      )
    ),
    tabPanel(
      "Ejemplos guiados",
      sidebarLayout(
        sidebarPanel(width = 4, class = "sidebar-panel",
          selectInput("dominio", "Dominio", choices = names(opciones)),
          uiOutput("preguntas_ejemplo_ui"),
          actionButton("ejecutar_ejemplo", "Responder ejemplo", class = "btn-primary"),
          actionButton("limpiar_ejemplo", "Limpiar", class = "btn-warning"),
          hr(),
          p("Use esta pestaña para revisar casos ya preparados y comparar respuesta final con trazabilidad.", class = "micro")
        ),
        mainPanel(width = 8,
          div(class = "content-panel",
            h4("Fuente"),
            div(class = "scroll-text", textOutput("fuente_ejemplo")),
            uiOutput("respuesta_ejemplo"),
            h4("Resumen de consulta"), uiOutput("resumen_ejemplo"),
            h4("Relacion directa seleccionada"), uiOutput("relacion_ejemplo"),
            h4("Relaciones candidatas"), uiOutput("candidatas_ejemplo"),
            h4("Relaciones descartadas"), uiOutput("descartadas_ejemplo")
          )
        )
      )
    ),
    tabPanel(
      "Consulta TXT",
      sidebarLayout(
        sidebarPanel(width = 4, class = "sidebar-panel",
          fileInput("archivo_txt", "Subir archivo .txt", accept = c(".txt", "text/plain")),
          textAreaInput("fuente_manual", "O pegar texto directamente", rows = 10, placeholder = "Pegue aqui una fuente textual si no desea subir archivo..."),
          textAreaInput("pregunta_txt", "Pregunta", rows = 4, placeholder = "Escriba aqui la pregunta sobre el texto..."),
          sliderInput("limite_vista", "Caracteres de vista previa", min = 1000, max = 12000, value = 4000, step = 1000),
          checkboxInput("mostrar_traza_txt", "Mostrar trazabilidad tecnica", value = TRUE),
          actionButton("responder_txt", "Responder", class = "btn-primary"),
          actionButton("limpiar_txt", "Limpiar consulta", class = "btn-warning"),
          hr(),
          p("Para textos largos, use la vista previa con desplazamiento y revise primero la respuesta final. Las tablas son de analisis tecnico.", class = "micro")
        ),
        mainPanel(width = 8,
          div(class = "content-panel",
            h4("Vista previa de la fuente activa"),
            div(class = "scroll-text", textOutput("vista_txt")),
            uiOutput("respuesta_txt"),
            h4("Resumen de consulta"), uiOutput("resumen_txt"),
            conditionalPanel("input.mostrar_traza_txt == true",
              div(class = "legend",
                span(class = "l-sel", "Relacion seleccionada"),
                span(class = "l-can", "Candidatas"),
                span(class = "l-des", "Descartadas"),
                span(class = "l-apo", "Apoyos")
              ),
              h4("Relacion directa seleccionada"), uiOutput("relacion_txt"),
              h4("Relaciones candidatas"), uiOutput("candidatas_txt"),
              h4("Relaciones descartadas"), uiOutput("descartadas_txt")
            )
          )
        )
      )
    ),
    tabPanel(
      "Trazabilidad",
      div(class = "content-panel",
        h3("Lectura de trazabilidad", class = "titulo"),
        p("La trazabilidad distingue lo que se uso para responder de lo que solo fue detectado como candidato."),
        uiOutput("traza_respuesta"),
        h4("Resumen"), uiOutput("traza_resumen"),
        h4("Relacion seleccionada"), uiOutput("traza_relacion"),
        h4("Candidatas"), uiOutput("traza_candidatas"),
        h4("Descartadas"), uiOutput("traza_descartadas")
      )
    ),
    tabPanel(
      "Expansion semantica",
      sidebarLayout(
        sidebarPanel(width = 4, class = "sidebar-panel",
          h4("Expansion controlada"),
          p("Detecta nuevo conocimiento sin alterar directamente las librerias base.", class = "micro"),
          actionButton("analizar_expansion", "Analizar expansion de la fuente actual", class = "btn-primary")
        ),
        mainPanel(width = 8,
          div(class = "content-panel",
            h3("Expansion semantica controlada", class = "titulo"),
            div(class = "info-card", tags$pre("detectado\n-> candidato\n-> validado localmente\n-> paquete de integracion\n-> revision humana\n-> pruebas\n-> consolidacion")),
            h4("Analisis exploratorio de la fuente actual"),
            verbatimTextOutput("resumen_expansion")
          )
        )
      )
    ),
    tabPanel(
      "Actualizacion controlada",
      div(class = "content-panel",
        h3("Estrategia de actualizacion de bases", class = "titulo"),
        uiOutput("tabla_actualizacion"),
        tags$hr(),
        p("La aplicacion puede preparar informacion revisable para Lexico, PLN, UDTMT y ADTRTextual, pero la consolidacion debe realizarse fuera de la app mediante revision y pruebas formales.")
      )
    ),
    tabPanel(
      "Reporte",
      div(class = "content-panel",
        h3("Exportacion basica", class = "titulo"),
        p("Permite descargar la respuesta final de la ultima consulta."),
        downloadButton("descargar_respuesta", "Descargar respuesta TXT")
      )
    )
  )
)

server <- function(input, output, session) {
  ultimo_detalle <- reactiveVal(NULL)
  fuente_actual <- reactiveVal(opciones[[1]]$fuente)
  pregunta_actual <- reactiveVal("")
  ignorar_archivo <- reactiveVal(FALSE)

  output$tabla_ecosistema <- renderUI({
    df <- data.frame(
      libreria = c("Lexico.DSNeuralRNAS", "PLN.DSNeuralRNAS", "UDTMT.DSNeuralRNAS", "ADTRTextual.DSNeuralRNAS", "ExpansionSemantica.DSNeuralRNAS", "ObservatorioSemantico.DSNeuralRNAS"),
      funcion = c(
        "Vocabulario, variantes, categorias y terminos nuevos",
        "Intencion, pregunta, conectores y preparacion semantica inicial",
        "Relaciones textuales y memoria transformacional",
        "Trayectoria, regimen, lectura transformacional y respuesta formal",
        "Candidatos, evidencias, focalizacion, seleccion y descarte",
        "Interfaz de observacion, consulta, trazabilidad y evaluacion"
      ),
      stringsAsFactors = FALSE
    )
    .obs_tabla_html(df, n = 20, tipo = "candidatas")
  })

  output$preguntas_ejemplo_ui <- renderUI({
    selectInput("pregunta_ejemplo", "Pregunta", choices = opciones[[input$dominio]]$preguntas)
  })

  output$fuente_ejemplo <- renderText({
    fuente_actual(opciones[[input$dominio]]$fuente)
    opciones[[input$dominio]]$fuente
  })

  observeEvent(input$ejecutar_ejemplo, {
    detalle <- ObservatorioSemantico.DSNeuralRNAS::responder_observatorio_semantico_ds(
      fuente = opciones[[input$dominio]]$fuente,
      pregunta = input$pregunta_ejemplo,
      devolver_detalle = TRUE
    )
    ultimo_detalle(detalle)
    fuente_actual(opciones[[input$dominio]]$fuente)
    pregunta_actual(input$pregunta_ejemplo)
  })

  observeEvent(input$limpiar_ejemplo, {
    ultimo_detalle(NULL)
    pregunta_actual("")
  })

  output$respuesta_ejemplo <- renderUI({
    d <- ultimo_detalle()
    .obs_respuesta_card(if (is.null(d)) "Presione Responder ejemplo." else d$respuesta)
  })
  output$resumen_ejemplo <- renderUI({
    .obs_tabla_html(.obs_resumen_detalle(ultimo_detalle()), n = 10, tipo = "candidatas")
  })
  output$relacion_ejemplo <- renderUI({
    d <- ultimo_detalle(); if (is.null(d)) return(.obs_tabla_html(NULL))
    .obs_tabla_html(d$relacion_directa_seleccionada, n = 1, tipo = "seleccionada")
  })
  output$candidatas_ejemplo <- renderUI({
    d <- ultimo_detalle(); if (is.null(d)) return(.obs_tabla_html(NULL))
    .obs_tabla_html(d$relaciones_directas_candidatas, n = 15, tipo = "candidatas")
  })
  output$descartadas_ejemplo <- renderUI({
    d <- ultimo_detalle(); if (is.null(d)) return(.obs_tabla_html(NULL))
    .obs_tabla_html(d$relaciones_directas_descartadas, n = 15, tipo = "descartadas")
  })

  observeEvent(input$archivo_txt, {
    ignorar_archivo(FALSE)
  })

  texto_txt <- reactive({
    manual <- if (is.null(input$fuente_manual)) "" else trimws(input$fuente_manual)
    if (nzchar(manual)) return(ObservatorioSemantico.DSNeuralRNAS::normalizar_texto_observatorio_ds(manual))
    if (!is.null(input$archivo_txt) && !isTRUE(ignorar_archivo())) {
      return(ObservatorioSemantico.DSNeuralRNAS::leer_txt_observatorio_ds(input$archivo_txt$datapath))
    }
    ""
  })

  output$vista_txt <- renderText({
    txt <- texto_txt()
    if (!nzchar(txt)) return("Suba un archivo TXT o pegue una fuente textual para visualizarla.")
    fuente_actual(txt)
    lim <- if (is.null(input$limite_vista)) 4000 else input$limite_vista
    vista <- substr(txt, 1, lim)
    if (nchar(txt) > lim) vista <- paste0(vista, "\n\n[...] Vista previa limitada a ", lim, " caracteres.")
    vista
  })

  observeEvent(input$responder_txt, {
    txt <- texto_txt()
    req(nzchar(txt), input$pregunta_txt)
    detalle <- ObservatorioSemantico.DSNeuralRNAS::responder_observatorio_semantico_ds(
      fuente = txt,
      pregunta = input$pregunta_txt,
      devolver_detalle = TRUE
    )
    ultimo_detalle(detalle)
    fuente_actual(txt)
    pregunta_actual(input$pregunta_txt)
  })

  observeEvent(input$limpiar_txt, {
    updateTextAreaInput(session, "fuente_manual", value = "")
    updateTextAreaInput(session, "pregunta_txt", value = "")
    ignorar_archivo(TRUE)
    ultimo_detalle(NULL)
    fuente_actual("")
    pregunta_actual("")
  })

  output$respuesta_txt <- renderUI({
    d <- ultimo_detalle()
    .obs_respuesta_card(if (is.null(d)) "Aun no hay respuesta TXT." else d$respuesta)
  })
  output$resumen_txt <- renderUI({
    .obs_tabla_html(.obs_resumen_detalle(ultimo_detalle()), n = 10, tipo = "candidatas")
  })
  output$relacion_txt <- renderUI({
    d <- ultimo_detalle(); if (is.null(d)) return(.obs_tabla_html(NULL))
    .obs_tabla_html(d$relacion_directa_seleccionada, n = 1, tipo = "seleccionada")
  })
  output$candidatas_txt <- renderUI({
    d <- ultimo_detalle(); if (is.null(d)) return(.obs_tabla_html(NULL))
    .obs_tabla_html(d$relaciones_directas_candidatas, n = 25, tipo = "candidatas")
  })
  output$descartadas_txt <- renderUI({
    d <- ultimo_detalle(); if (is.null(d)) return(.obs_tabla_html(NULL))
    .obs_tabla_html(d$relaciones_directas_descartadas, n = 25, tipo = "descartadas")
  })

  output$traza_respuesta <- renderUI({
    d <- ultimo_detalle()
    .obs_respuesta_card(if (is.null(d)) "Ejecute una consulta primero." else d$respuesta, subtitulo = "Ultima respuesta evaluada")
  })
  output$traza_resumen <- renderUI({
    .obs_tabla_html(.obs_resumen_detalle(ultimo_detalle()), n = 10, tipo = "candidatas")
  })
  output$traza_relacion <- renderUI({
    d <- ultimo_detalle(); if (is.null(d)) return(.obs_tabla_html(NULL))
    .obs_tabla_html(d$relacion_directa_seleccionada, n = 1, tipo = "seleccionada")
  })
  output$traza_candidatas <- renderUI({
    d <- ultimo_detalle(); if (is.null(d)) return(.obs_tabla_html(NULL))
    .obs_tabla_html(d$relaciones_directas_candidatas, n = 30, tipo = "candidatas")
  })
  output$traza_descartadas <- renderUI({
    d <- ultimo_detalle(); if (is.null(d)) return(.obs_tabla_html(NULL))
    .obs_tabla_html(d$relaciones_directas_descartadas, n = 30, tipo = "descartadas")
  })

  observeEvent(input$analizar_expansion, {
    txt <- fuente_actual()
    if (!nzchar(txt)) {
      output$resumen_expansion <- renderText("No hay fuente actual. Ejecute un ejemplo o una consulta TXT primero.")
      return()
    }
    if (!requireNamespace("ExpansionSemantica.DSNeuralRNAS", quietly = TRUE)) {
      output$resumen_expansion <- renderText("ExpansionSemantica.DSNeuralRNAS no esta instalada.")
      return()
    }
    res <- tryCatch({
      dx <- ExpansionSemantica.DSNeuralRNAS::analizar_expansion_semantica_ds(fuente = txt)
      paste(capture.output(str(dx, max.level = 1)), collapse = "\n")
    }, error = function(e) {
      paste("No fue posible ejecutar el analisis de expansion:", conditionMessage(e))
    })
    output$resumen_expansion <- renderText(res)
  })

  output$resumen_expansion <- renderText("Presione Analizar expansion de la fuente actual.")

  output$tabla_actualizacion <- renderUI({
    df <- data.frame(
      base = c("Lexico", "PLN", "UDTMT", "ADTRTextual", "ExpansionSemantica"),
      actualiza = c(
        "terminos, variantes, familias lexicas y sinonimos funcionales",
        "formas de pregunta, conectores, intenciones y operadores semanticos",
        "relaciones origen-relacion-destino y memoria textual",
        "trayectorias, regimenes y lecturas transformacionales",
        "reglas de focalizacion, candidatos, descartes y evidencias"
      ),
      control = c(
        "plantilla y revision humana",
        "pruebas de intencion y cobertura",
        "validacion de relaciones y evidencias",
        "coherencia con lectura formal",
        "test de respuesta final y trazabilidad"
      ),
      stringsAsFactors = FALSE
    )
    .obs_tabla_html(df, n = 10, tipo = "candidatas")
  })

  output$descargar_respuesta <- downloadHandler(
    filename = function() paste0("respuesta_observatorio_", Sys.Date(), ".txt"),
    content = function(file) {
      d <- ultimo_detalle()
      txt <- if (is.null(d)) "No hay respuesta generada." else d$respuesta
      writeLines(txt, file, useBytes = TRUE)
    }
  )
}

shinyApp(ui, server)
