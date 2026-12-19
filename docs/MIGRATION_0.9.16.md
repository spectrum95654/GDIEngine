# Migración 0.9.16

Se centraliza infraestructura gráfica reutilizable procedente de PredatorNative, sin incorporar su lógica funcional. GDINativeHost.hpp expone creación tipada de controles, pintura de etiquetas, switches, selectores y elementos owner-draw; las operaciones delegan al motor existente. GDICurve permite vista alternativa sin edición y previsualización de marcadores. GDIPredator incorpora un pintor de resumen de hardware que recibe únicamente datos. GDIUI y GDIVisualMetrics centralizan paletas y métricas compartidas.

Estándar: GDI + SSE2 + DIBSection reutilizable + BitBlt; sin backend alternativo ni ISA adicional. Enlace estático y módulos opcionales. Catálogo regenerado y ejemplos Studio actualizados. 35 pruebas portátiles aprobadas; pruebas nativas añadidas pero no ejecutadas en este entorno Linux. Validar MSVC x64 y GDIStudio antes de distribuir binarios.
