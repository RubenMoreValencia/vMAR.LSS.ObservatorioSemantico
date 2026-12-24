# LSS-H20 · Observatorio integrado

La API `integrado.h` coordina el Observatorio español y la ruta nativa H19. Para inglés utiliza el perfil EN y el contrato común de firmas. La ruta española ejecuta ambos motores y conserva sus resultados originales. Las firmas se proyectan mediante identificadores curados, con polaridad, modalidad y evidencia de bytes UTF-8.

`lss_h20_write_json` escribe el esquema `lss.h20.integrated.v1` con documento, revisión, idioma, fuente, perfil y firmas. El llamador administra el flujo. El resultado original del Observatorio español conserva sus exportaciones JSON, HTML y DOT.

La sesión de memoria reside en Validacion. El consumidor aporta explícitamente el índice de firma y los límites de predicado. Se comprueba que el intervalo pertenezca a la evidencia y respete UTF-8. La identidad lingüística del predicado sigue siendo responsabilidad del anotador. Las revisiones sin firma recuperable pueden registrarse sin observación. Los desacuerdos H16 requieren claves iguales, polaridad opuesta, afirmaciones no modales y documentos activos distintos.

La opción CMake `LSS_H20_INTEGRATED` requiere los objetivos H19 y `vmar_lss_obs_integrado` en el espacio de integración. El paquete incluye la configuración reproducible.
