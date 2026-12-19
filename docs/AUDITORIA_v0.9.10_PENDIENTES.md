# GDIEngine v0.9.10 — auditoría de los 24 pendientes

Base: v0.9.9 y lista g.txt. Esta revisión es un avance, no una certificación de los 52 puntos originales. No se realizó compilación MSVC ni ejecución Win32: todos los cambios de interfaz requieren esa validación. Las 32 pruebas portables pasan; no equivalen a una validación del producto gráfico.

| N.º | Estado | Alcance y limitación |
|---|---|---|
| 1 | Implementado en fuente | Grid/TreeView: iconografía y casillas por nodo independientes de la selección; prueba Win32 añadida, no ejecutada. |
| 2 | Implementado en fuente | Padre/hijo y ranura de contenido; edición, reubicación, copia y eliminación de subárboles, exportación C++. Validar contenedores y DPI en Windows. |
| 3 | Parcial | Columnas congeladas integradas en Grid; modelo de filtros y grupos para proveedor virtual. Falta editor interactivo y sincronización completa con selección. |
| 4 | Implementado en fuente | Gráfico científico con hasta cuatro ejes Y, X común, vectores y bandas de tolerancia; demostración y pruebas de geometría. Falta validación visual. |
| 6 | Implementado en fuente | Calendario mensual de intervalo opcional, arrastre dentro del mes y selección por teclado; no reemplaza el selector doble. No hay arrastre continuo entre meses. |
| 7 | Parcial | Caché opcional de geometría científica, con revisión gestionada por el llamador; falta extender a otras geometrías. |
| 9 | Pendiente | Auditoría diferencial individual de todos los controles; no certificada. |
| 10 | Pendiente | Liberación automática global al cerrar la última interfaz; no implementada en esta revisión. |
| 11 | Pendiente | Validación dinámica DPI con monitores físicos; requiere Windows y hardware. |
| 13 | Parcial | Proyección virtual por índices con ruta identidad sin almacenamiento; pruebas portables. Falta benchmark de render y navegación masiva en Windows. |
| 14 | Parcial | Transformaciones afines 2D y alcance RAII de transformación GDI; no aplicadas de forma universal a HWND ni bitmaps. |
| 15 | Parcial | Composición raster ordenada de capas con opacidad y transparencia, sobre búfer de salida opaco. No hay árbol general de capas. |
| 17 | Pendiente | Inspector especializado para cada uno de los 70 tipos. |
| 18 | Pendiente | Galería visual exhaustiva de iconos. |
| 19 | Parcial | Selector jerárquico indentado, cambios de padre mediante menú y modelo jerárquico. Falta árbol visual expandible dedicado. |
| 24 | Parcial | Anclajes relativos en contenedores y exportación de layout anidado; validar redimensionamiento y cubrir layout adaptable completo. |
| 26 | Pendiente | Zoom independiente del lienzo. |
| 28 | Pendiente | Diseño de múltiples ventanas por proyecto. |
| 29 | Pendiente | Editor visual de menús. |
| 30 | Pendiente | Diseñador visual de OSD y notificaciones. |
| 31 | Pendiente | Diseñador visual de diálogos y bandeja. |
| 32 | Pendiente | Personalización y vinculación de tipografía, métricas y temas. |
| 33 | Pendiente | Editor visual de eventos y callbacks C++. |
| 35 | Pendiente | Vista previa interactiva con datasets editables. |

Balance: 4 implementados en código fuente, 7 parciales y 13 pendientes. Ninguno de los cambios nativos se declara validado en Windows.

## Validación recomendada

Ejecutar los workflows de compilación y auditoría existentes en Windows x64; probar los ejemplos de Grid, TreeView, gráficos científicos, selección de fechas y diseñador; verificar exportación de proyectos con contenedores anidados. Medir consumo de RAM privada, GDI/USER handles, DPI, tiempos de pintura e invalidación antes de promover esta versión a estable. No se presentan cifras de rendimiento Win32 no medidas.
