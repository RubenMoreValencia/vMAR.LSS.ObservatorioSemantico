# Correspondencia funcional

| R original | C23 | Alcance |
|---|---|---|
| normalizar_texto_observatorio_ds | fold y tokenización internos | Comparación española |
| leer_txt_observatorio_ds | lss_obs_read_txt | UTF-8, BOM y alternativa Latin-1 |
| ejemplos_observatorio_semantico_ds | lss_obs_example_at | 17 consultas de 4 dominios |
| responder_observatorio_semantico_ds | lss_obs_query | Consulta a motores C y respaldo adaptado |
| .obs_respuesta_insuficiente | selección del núcleo H08 | Política explícita de selección |
| .obs_oraciones y .obs_puntuar_oraciones | evidencia y score | Respaldo de evidencia directa |
| .obs_extraer_relacion_simple | lss_obs_get_direct_relation | Plantillas de dominio heurísticas |
| .obs_responder_por_evidencia_directa | modo directo | Oración, puntajes y trazabilidad |
| app.R y ejecutar_observatorio_semantico_ds | CLI, HTML, JSON y DOT | Adaptación para inspección local |

El oráculo R compara puntuación y mejor oración de respaldo en ocho casos. No certifica equivalencia integral de la interfaz Shiny ni de la generación de respuestas del motor R completo. Los archivos en reference proceden del ZIP SemLexPLN suministrado. La licencia original se conserva allí.
