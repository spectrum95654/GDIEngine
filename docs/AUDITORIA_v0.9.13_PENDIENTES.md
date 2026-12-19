# Auditoría v0.9.13 — asistencia visual C++

Base v0.9.12. Se conserva el alcance de los 24 pendientes anteriores en `AUDITORIA_v0.9.12_PENDIENTES.md`; esta versión no los declara completados.

| Punto nuevo aprobado | Estado en fuente / límites |
|---|---|
| Abrir un solo CPP/HPP y editar visualmente | Implementado para llamadas directas y geometría literal; no hay compilador ni interpretación de expresiones arbitrarias. |
| Reglas y guías | Reglas en el lienzo; coincidencia de bordes al arrastrar; distancias de geometría mediante inspector. |
| Cuadrícula de 1 px | Precisión de edición de 1 px físico / 1 DIP lógico. Cuadrícula visual de marcas mayores para evitar ruido. |
| Selección múltiple | Ctrl+clic, selección de elementos editables del grupo, arrastre y alineación por cuatro bordes. |
| Inspector de métricas | Superposiciones, separaciones y posible recorte de etiqueta. Detección de uniformidad y recorte heurística; no inspección semántica de layout. |
| Comparador visual | Original y edición en un lienzo desplazable con muestras; no ejecuta el proyecto. |
| Simulador DPI | 96/120/144/192 DPI con override de subárbol del motor; no altera Windows ni las coordenadas del documento. |
| Diseño/interactivo | Selección/arrastre frente a prueba de controles de muestra. |
| Desconocidos | Geometría no resuelta o condicional bloqueada; otras llamadas contadas y fuente preservada. |
| Guardado diferencial | Parches por rango, historial común y diff, verificación de cambios externos, salida en la misma extensión y sustitución mediante temporal. |
| Paleta inteligente | Búsqueda de 70 tipos por nombre/categoría/API/cabecera/evento/propiedad; referencia, muestras nativas y copia de ejemplo. |
| Predator, tarjetas, gráficos e iconos | Acceso a galerías existentes dentro de Studio; 213 iconos en la página de acciones; edición geométrica de ciertos pintores directos. Inserción automática, modificación de estilos/iconos/datos y reconocimiento integral de consumidores aún pendientes. |

## Validación

- 35/35 pruebas portables CMake Release aprobadas, incluida suite `studio_source` y auditoría de arquitectura. Se prueban el round-trip, rangos geométricos, CRLF, comentarios, cadenas raw, expresiones dinámicas, historial, búsqueda, solapamiento, RECT y directivas condicionales.
- Se añadió `smoke_source_editor` a la prueba de GDIStudio para crear muestras, modificar geometría, comparar, simular DPI y deshacer en Windows.
- No se ha ejecutado el smoke Win32 ni se ha compilado con MSVC en este entorno. No se certifica la fidelidad visual ni la equivalencia semántica de archivos reales; verificar el diff y compilar antes de adoptar cambios.
- Los 24 pendientes previos no se cierran por esta revisión; las galerías y datos de muestra no sustituyen los editores de menús, OSD, diálogos o eventos que siguen pendientes.
