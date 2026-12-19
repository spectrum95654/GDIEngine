# GDIEngine v0.9.7 — Cobertura de gráficos y catálogo de diseño

Base: v0.9.6. No cambia la API de los gráficos avanzados ni los módulos opcionales. No se modifica la fuente Segoe UI Regular, tamaños de texto, paletas o política de doble búfer. Se corrige el título de GDIStudio que aún decía v0.9.4.

## Renderizado

- `detail/GDIChartCoverage.hpp`: máscara de cobertura 4×4 mediante cuatro sublíneas de barrido. Las intersecciones se ordenan y se acumulan por intervalos. La composición sobre el fondo real usa SSE2 (cuatro píxeles BGRX por vector) y una referencia escalar con el mismo redondeo. La variante circular de un solo color reutiliza directamente `compose_coverage` (ocho píxeles por iteración).
- Círculos, anillos y medidores: radios analíticos y sectores angulares. Se comprueban primero las zonas completamente interiores y exteriores; solo se muestrean los bordes. Todos los sectores se componen juntos, sin juntas del fondo entre colores. El medidor conserva el arco, grosor y paleta originales.
- Radar: `SmoothStroke` para los contornos y la rejilla diagonal, relleno de cobertura sobre los píxeles existentes. Área: un polígono por tramo contiguo, sin conectar muestras faltantes. En series muy densas se conserva el relleno reducido por columnas y la línea con extremos del motor existente.
- Heatmap, histograma y barras apiladas: límites enteros compartidos, rectángulos semiabiertos, separación reducida si la celda solo tiene un píxel, base de barras alineada al borde inferior. No se difuminan las aristas ortogonales.
- Se usa `PaintDibLease` con el presupuesto de raster de 256 KiB existente; las superficies que exceden ese límite son temporales y respetan el límite de 16 MiB. No hay caché de imágenes por gráfico, hilo, temporizador nuevo ni dependencia. La transferencia opaca es `BitBlt`; los trazos transparentes conservan `AlphaBlend`. Si falla la adquisición, se utiliza el dibujo GDI de respaldo cuando está disponible.
- Texto: `create_font()` ya solicita `CLEARTYPE_QUALITY`, Segoe UI Regular de 12 DIP; `DrawContext::text` pinta con GDI al tamaño final, no por escalado de imagen. Iconos: ya utilizan máscaras de cobertura, DIBSection y composición SSE2. Se conservan ambos mecanismos; no se fuerza ClearType si Windows lo deshabilita ni se cambia globalmente su configuración. La nitidez visual real depende del DPI, fuente instalada y configuración del sistema.

## Diseñador ampliado

De 14 a 56 tipos en ocho categorías. Los 14 índices originales se conservan para leer documentos `.gdid` anteriores. El catálogo reutiliza siete botones y un selector de categoría, evitando 56 HWND permanentes. Se reutiliza también el selector de nodos. Se pueden insertar/arrastrar los tipos añadidos, modificar sus propiedades genéricas, guardar, cargar y exportar C++.

- Controles básicos y selección/navegación (14 tipos anteriores).
- Entradas y acciones: contraseña con botón ojo, etiquetas, pestañas, split button, toolbar, entrada numérica, sección expandible.
- Progreso, color y datos: anillo, semicircular, vertical, segmentado, paleta, grid, curva térmica.
- Gráficos I y II: área, anillo, pie, medidor, medidor semicircular, radar, heatmap, barras apiladas, histograma, sparkline, barras verticales/horizontales, series y loading (fase estática).
- Estado, historial, tarjetas y listas: badges, capacidad, estado vacío, breadcrumb, timeline, centro de notificaciones, comparación, info card, card, panel técnico, indicador, aviso, fila de lista e iconografía de lista.
- Menú Paneles: tamaños de lienzo 480×340, 640×480, 800×600, 1024×768 y ajuste al espacio disponible. Nunca reduce el documento por debajo de los nodos existentes. El lienzo puede seguir recortado cuando se elige un tamaño mayor que el espacio de edición; todavía no hay zoom/pan independiente.

`GDIStudioComponents.hpp` es un adaptador de diseño/exportación; no se enlaza automáticamente en otras aplicaciones. Los documentos con tipos nuevos incluyen este encabezado en el C++ exportado y deben enlazar los módulos completos. Los tipos anteriores conservan sus llamadas directas y la selección modular. Los controles nativos añadidos usan las funciones reales del motor. Los gráficos y widgets de pintura se alojan en un HWND con datos de ejemplo y repintado regional. El texto y el valor del nodo configuran las muestras; el usuario conecta sus propios datos, opciones, eventos y lógica de aplicación. No todos los servicios (OSD, bandeja, diálogos modales, menús de acciones, etc.) son componentes de lienzo; ni todos los controles tienen todavía un inspector específico. Se conserva el formato de documento v1 y los IDs originales.

## Validación

- 30/30 pruebas portables aprobadas en Linux. `chart_coverage_tests` verifica polígonos cóncavos/recortados, rectángulos exactos, anillos y sectores múltiples, equivalencia SSE2/escalar con datos de fondo variables y colas no múltiplos de cuatro. Benchmark portable 320×180 contra referencia 4×4 exhaustiva, sin umbrales de tiempo. Una ejecución: polígono 0.105 ms frente a 88.818 ms, 547 píxeles de cobertura parcial y cero diferencias respecto a referencia; anillo 0.702 ms frente a 10.213 ms, cero diferencias. Tiempos de CPU locales, no comparables directamente con GDI Win32 ni con v0.9.6.
- Se ejecutaron variantes con `-march=sandybridge -mno-avx -mno-avx2` y `GDI_ENGINE_SCALAR_COMPOSITION=1`. No se añaden instrucciones AVX o AVX2; la prueba en hardware Sandy Bridge sigue pendiente.
- `generation_tests.cpp` amplía la comprobación Win32 con equivalencia de recorte en gráficos, fuente pedida a 96/144/192 DPI y creación/destrucción de 42 componentes nuevos, con recuento exacto GDI/USER tras calentamiento en ambos temas. No se han ejecutado estas pruebas MSVC aquí.
- `GDIStudio --benchmark resultado.csv` incluye `advanced_charts_full` y `advanced_charts_region` a 96/144/192 DPI. Comparar los CSV de compilaciones equivalentes con `GDI_ENGINE_SCALAR_COMPOSITION=ON/OFF`. Las mediciones de Windows y la comprobación visual de nitidez y parpadeo quedan pendientes.
