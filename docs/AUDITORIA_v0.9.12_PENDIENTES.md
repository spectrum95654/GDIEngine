# Auditoría GDIEngine v0.9.12 — pendientes originales

Base: v0.9.11. La numeración conserva los 24 puntos de g.txt. «Implementado en fuente» no implica validación gráfica en Windows. La arquitectura obligatoria se priorizó en esta revisión.

| N.º | Estado | Alcance y límites |
|---:|---|---|
| 1 | Implementado en fuente | TreeView/Grid con iconos y checks independientes. |
| 2 | Implementado en fuente | Jerarquía de contenedores, reubicación y exportación. |
| 3 | Parcial | Columnas congeladas, filtros, grupos y selección simple por índice de origen; falta editor visual y selección múltiple proyectada. |
| 4 | Implementado en fuente | Gráfico científico multieje, vectores y bandas. |
| 6 | Implementado en fuente | Intervalo mensual por arrastre y teclado; no arrastre continuo entre meses. |
| 7 | Parcial | Caché de geometría científica e iconos; no universal. |
| 9 | Pendiente | Auditoría individual de invalidación diferencial y regiones de pintura de los 70 componentes. La política de transferencias no sustituye esa prueba. |
| 10 | Parcial avanzado | Superficies y caché compartida de iconos liberadas al cerrar última ventana registrada por hilo. Recursos propios del consumidor requieren liberación explícita. |
| 11 | Pendiente | DPI dinámico en varios monitores físicos. |
| 13 | Parcial avanzado | Índice inverso binario/denso y pruebas de 100 000 filas, identidad sin reserva masiva; falta benchmark nativo. |
| 14 | Parcial | Transformaciones afines y RAII GDI; cobertura no universal. |
| 15 | Parcial avanzado | Composición raster de capas SSE2, sobre destino opaco; falta árbol general de capas. |
| 17 | Parcial | Referencia por componente; falta inspector especializado editable. |
| 18 | Parcial avanzado | Catálogo completo de las cuatro familias, selección visual de iconos en página de componentes y 13 acciones reales; falta galería exhaustiva integrada en el diseñador. |
| 19 | Parcial | Selector jerárquico y reubicación; falta árbol expandible dedicado. |
| 24 | Parcial | Anclajes y layout relativo de hijos; falta layout adaptable completo. |
| 26 | Implementado en fuente | Zoom 50–200 %, coordenadas lógicas conservadas y escala de preview nativa; validar controles y transiciones en Windows. |
| 28 | Implementado en fuente | Hasta 16 ventanas, cambio de ventana, guardado conjunto y exportación C++ en un ejecutable. Interfaz usa nombres predeterminados; falta edición visual de nombres. |
| 29 | Pendiente | Editor visual de menús. |
| 30 | Pendiente | Diseñador visual de OSD y notificaciones. |
| 31 | Pendiente | Diseñador visual de diálogos y TrayIcon. |
| 32 | Pendiente | Editor de tipografía, métricas y temas por proyecto. |
| 33 | Pendiente | Editor visual de eventos y callbacks; exportación genera archivos de eventos separados. |
| 35 | Pendiente | Vista previa con datasets editables. |

## Arquitectura y cambios de comportamiento

- Política de producción: GDI + SSE2 + DIBSection reutilizable + BitBlt. Se sustituyen StretchBlt, StretchDIBits y AlphaBlend; se elimina la selección de composición escalar y el enlace msimg32. La auditoría de código fuente bloquea APIs prohibidas en include/src/examples. Los benchmarks comparativos permanecen aislados.
- La composición de píxeles usa SSE2 con colas escalares; los cálculos de geometría y muestreo pueden ser escalares. Los controles Win32 del sistema conservan su comportamiento propio. La política estática no demuestra cobertura de todas las rutas dinámicas.
- paint_frame/paint_region no tienen fallback directo; si no hay superficie compatible devuelven false. El consumidor debe tratar errores. Las superficies temporales tienen límites de seguridad (8192 por dimensión y 16 777 216 píxeles totales). No se promete soporte de DC de impresora.
- El ciclo de vida automático se aplica a las ventanas registradas, por hilo. Los workspaces de propiedad del cliente se liberan por su propietario.

## Validación

- CMake portable Release: 34/34 pruebas aprobadas, incluida política estática y comparación de composición SSE2.
- Generador C++ de proyectos de ejemplo: basic, all y multi generados correctamente. No equivale a compilación de esos proyectos Win32.
- Catálogo reproducido: 70 tipos, 213 entradas de iconografía, 83 cabeceras raíz, 26 módulos y 348 nombres de índice léxico. Las muestras visuales son esquemas/SVG, no capturas nativas.
- Sin entorno MSVC/Windows ni monitores físicos en esta ejecución. No se ha validado el aspecto Win32, consumo real, DPI físico ni compilación de GDIStudio o proyectos generados. Los workflows incluyen verificaciones de producción y compilación de ejemplos exportados.
