# Auditoría GDIEngine v0.9.11 — 24 pendientes originales

Base: v0.9.10 y numeración de g.txt. No se declaran validados los cambios nativos sin ejecutar Windows. Estado: 4 implementados previamente, 9 parciales, 10 pendientes y 1 galería completada como documentación externa (integración Studio parcial). El objetivo completo de los 24 puntos sigue abierto.

| N.º | Estado | Alcance verificado en fuente y trabajo restante |
|---:|---|---|
| 1 | Implementado en fuente | TreeView/Grid con iconos y checks independientes. Validación Win32 pendiente. |
| 2 | Implementado en fuente | Jerarquía de contenedores, reubicación y exportación. En esta revisión se usan contenedores vacíos reales y se conectan anclajes en preview. |
| 3 | Parcial | Columnas congeladas y ProjectedGrid con filtro/grupo, adaptación de lectura/edición y selección simple por índice de origen. Falta editor visual y selección múltiple integrada; grupos de solo lectura. |
| 4 | Implementado en fuente | Gráfico científico con hasta cuatro ejes Y, X común, vectores y bandas. Validación visual pendiente. |
| 6 | Implementado en fuente | Arrastre de intervalo mensual y teclado. No incluye arrastre continuo entre meses. |
| 7 | Parcial | Caché opcional de geometría científica; no universal. |
| 9 | Pendiente | Auditoría de invalidación de cada control y regiones de pintura. |
| 10 | Parcial | Liberación automática de superficies de pintura al cerrar la última ventana principal registrada por hilo. No libera cachés de propiedad del llamador ni garantiza liberación global de iconografía. Prueba Win32 añadida, sin ejecutar. |
| 11 | Pendiente | DPI dinámico en varios monitores físicos; requiere hardware Windows. |
| 13 | Parcial | Proyección virtual, ruta identidad O(1), conversión de índices y adaptación a Grid; falta benchmark nativo de listas masivas. |
| 14 | Parcial | Transformaciones afines 2D y alcance GDI RAII. Falta cobertura universal. |
| 15 | Parcial | Composición raster de capas ordenadas sobre destino opaco. Falta árbol general de capas. |
| 17 | Parcial | Referencia específica de los 70 componentes en el diseñador y catálogo; no es un inspector especializado editable. |
| 18 | Documentación completa; Studio parcial | Galería externa de 213 símbolos con 3 tamaños; selector básico con dibujo en Studio. Falta galería exhaustiva de las cuatro familias dentro de Studio. |
| 19 | Parcial | Selector jerárquico indentado y reubicación. Falta árbol expandible dedicado. |
| 24 | Parcial | Anclajes de hijos relativos y aplicados en preview y exportación. Falta validación nativa y layout adaptable completo. |
| 26 | Pendiente | Zoom independiente del lienzo. |
| 28 | Pendiente | Múltiples ventanas por proyecto. |
| 29 | Pendiente | Editor visual de menús contextuales y desplegables. |
| 30 | Pendiente | Diseñador visual de OSD y notificaciones. |
| 31 | Pendiente | Diseñador visual de diálogos y bandeja. |
| 32 | Pendiente | Edición y vinculación de tipografía, métricas y temas por proyecto. |
| 33 | Pendiente | Editor visual de eventos y callbacks C++. |
| 35 | Pendiente | Vista interactiva con datasets editables. |

## Pruebas

- CMake portable Release: 32/32 aprobadas (incluye pruebas de proyección e inventario de componentes).
- Generación de catálogo a partir de las cabeceras y geometrías reales mediante compilación C++17 de un adaptador SVG. Las representaciones no son capturas GDI ni prueban renderización Win32.
- Sin MSVC, ejecución de Studio, métricas de rendimiento ni verificación en monitores físicos. No certificar estabilidad de esta revisión hasta completar esas pruebas.

## Compatibilidad

Usar `GDI_ENGINE_CALENDAR_CHANGED` por nombre; su número cambia de 0x7107 a 0x7109 para no colisionar con la notificación rotatoria. Los clientes con números literales deben corregirse y recompilarse. Los tipos de diseño y el formato GDI-DESIGN 3 se mantienen. La API ProjectedGrid y el registro de ventanas son opt-in.
