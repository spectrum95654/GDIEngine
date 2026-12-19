# Auditoría individual de los 52 puntos — GDIEngine v0.9.8

Base: `GDIEngine_v0.9.7_source.zip`. Inventario estático de encabezados, implementaciones, modelos, Studio, CMake, pruebas y workflows. Los números conservan exactamente la propuesta aprobada. El estado **existente** indica que no se duplicó la capacidad; **implementado** indica código incluido en esta entrega; **parcial** indica que solo una parte del alcance está disponible; **pendiente** indica que no se implementó. Los estados de implementación no equivalen a validación visual ni compilación en Windows.

## A. Nuevos componentes (1–6)

| # | Requisito | Evidencia en v0.9.7 | Estado en v0.9.8 / trabajo restante |
|---:|---|---|---|
| 1 | TreeView | `GDIGrid.hpp`: `grid_set_tree`, `GridTreeInfo`, `GridTreeToggle`; selección y filas virtuales | **Parcial**: TreeView de diseñador sobre Grid, con nodos expandibles. Modelo genérico, iconos/casillas por nodo y API independiente no completados. |
| 2 | Contenedores y paneles | `GDILayout.hpp`: stack, grid, anclajes; `GDIVisualModels.hpp`: `DockLayoutModel`; `GDIWidgets.hpp`: expandibles y splitter | **Parcial**: reutilizados anclajes y Dock; contenedores GroupBox, ScrollPanel, SplitPanel y Accordion anidados todavía sin editor/serialización jerárquica. |
| 3 | Grid avanzado | `GDIGrid.hpp`: selección múltiple, edición, rangos, cabeceras agrupadas, árbol, copia/pega, orden indicado al host; `GDILogView.cpp`: filtros de registros | **Parcial**: nuevo adaptador PropertyGrid en catálogo. No se repitió selección/edición existentes. Faltan filtrado general, agrupación de filas y columnas congeladas en Grid. |
| 4 | Gráficos científicos | `GDIChart.hpp`: series, barras, área, radar, histograma, inspección y referencia; `ChartViewport` en `GDIVisualModels.hpp` | **Parcial**: ScatterChart XY con ejes independientes lineales/logarítmicos y PolarChart con escala radial; usan `SmoothStroke` y el búfer existente. Faltan ejes múltiples etiquetados, vectores y bandas de tolerancia. |
| 5 | Dial/RotaryKnob | `gauge_chart` de solo pintura y modelos de slider | **Implementado**: `GDIRotary.hpp` reutiliza gauge, permite mouse, teclado, lectura y setter silencioso, notificación `GDI_ENGINE_ROTARY_CHANGED`. Rango 0–100; accesibilidad avanzada y pruebas Win32 pendientes. |
| 6 | DatePicker y TimePicker | `GDIDropdown.hpp`, `GDIControls.hpp`, modelos de entradas; no selector especializado | **Parcial**: `GDIDateTime.hpp`, fecha año/mes/día (1900–2100) con días válidos y hora HH:MM de 24 h. Reutiliza dropdowns. Falta calendario mensual visual y selección de intervalos. |

## B. Optimización del motor (7–16)

| # | Requisito | Evidencia en v0.9.7 | Estado en v0.9.8 / trabajo restante |
|---:|---|---|---|
| 7 | Caché de geometrías de gráficos | `IconWorkspace` y máscaras de iconos; `detail/GDIChartCoverage.hpp`: cobertura por filas; búferes compartidos | **Parcial**: caché de iconos existente se conserva. No se añadió caché de geometría de gráficos por falta de mediciones de coste/beneficio. |
| 8 | Presupuesto configurable de memoria gráfica | `IconWorkspace::set_cache_budget`; `GDIResources.hpp` límites fijos para DIB | **Implementado**: `PaintCacheLimits`, `paint_cache_stats`, `set_paint_cache_limits` por hilo, permiten reducir/inhabilitar retención con liberación diferida segura; DIB transitorio sigue disponible. |
| 9 | Invalidación diferencial | `invalidate_transition`, `paint_region`, `GDIExtraControls.cpp`, diseñador v0.9.7 | **Parcial**: conservada, guías del diseñador invalidan franjas locales; movimientos múltiples utilizan `ChildLayoutBatch`. Auditoría exhaustiva de todos los caminos y repintados pendientes. |
| 10 | Recursos al cerrar ventanas | `GdiOwner`, `DibSurface::reset_checked`, `release_paint_surfaces`, lease reentrante | **Existente/parcial**: RAII y liberación explícita existentes, nuevo presupuesto. No liberar automáticamente caché compartida por cada HWND; falta política de cierre de la última GUI consumidora. |
| 11 | DPI dinámico por monitor | `window_dpi`, `scale`, `WM_DPICHANGED`, `WM_DPICHANGED_AFTERPARENT` en Studio y controles | **Existente/ampliado**: proyecto exportado aplica DPI y vuelve a posicionar/actualizar fuente. Pruebas físicas multimonitor pendientes. |
| 12 | Recorte complejo | `GDIResources.hpp`: clipping regional; `gdi_tests.cpp`: referencia Win32 disjunta | **Existente**: se conserva; test de presupuesto comprueba camino transitorio. |
| 13 | Virtualización | `GDIGrid.hpp`: callback de celdas visibles; `GDILogView.cpp`, modelos de listas | **Existente/parcial**: no se duplicó; extrapolación a todos los catálogos/listas no auditada dinámicamente. |
| 14 | Transformaciones 2D | GlyphCanvas/geometría, `scale`, viewport | **Parcial**: proyección XY/polar nueva y escalado existentes; falta API afín general para rotación y capas. |
| 15 | Composición de capas transparentes | `GDIStroke.hpp`: DIB premultiplicado + `AlphaBlend` | **Parcial**: se mantiene el camino transparente; no hay árbol de capas compositadas de propósito general. |
| 16 | Estados visuales centralizados | `GDIUI.hpp`: `ControlVisual`, `control_colors`; `GDIActionModel.hpp`, `GDITheme.hpp`, `GDIVisualMetrics.hpp` | **Existente/parcial**: se reutilizan las API, incluida la paleta del gauge. No se cambió masivamente el estilo de controles. |

## C. Diseñador profesional (17–36)

| # | Requisito | Evidencia en v0.9.7 | Estado en v0.9.8 / trabajo restante |
|---:|---|---|---|
| 17 | Inspector especializado | `designer.cpp`: seis campos genéricos; `create_property_grid` en Grid | **Parcial**: PropertyGrid de ejemplo, selector de icono y anclajes; faltan esquemas de propiedades por cada tipo y edición de datos/estilos. |
| 18 | Selector de iconografía | `glyph_name`, `glyph_category`, catálogos UI/lista/Predator | **Parcial**: menú de iconos de catálogo básico completo para Button, persistido/exportado; falta selector visual de los catálogos de lista y Predator y aplicación a otros tipos. |
| 19 | Árbol jerárquico | Selector plano en Studio; adaptador de árbol en Grid | **Parcial**: TreeView como componente y grupos persistidos. Falta árbol real de la jerarquía de diseño y contenedores padre/hijo. |
| 20 | Selección múltiple | Solo `selected` en `designer.cpp` | **Implementado**: `DesignSelection`, Ctrl+clic, Ctrl+A, contorno múltiple y movimiento conjunto. |
| 21 | Copiar/pegar/duplicar | Clipboard de C++ y `detail/GDIClipboard.hpp`; no operaciones de nodos | **Implementado**: clipboard Unicode del documento parcial, Ctrl+C/V/D, identificadores nuevos y geometría relativa; conserva grupo/anclajes/icono. Pegar rechaza diseños que no caben. |
| 22 | Agrupar/desagrupar | Sin agrupación en `DesignNode` | **Implementado**: grupos planos persistidos y selección/movimiento en conjunto. No son contenedores anidados. |
| 23 | Alinear/distribuir | Ajuste a cuadrícula de 4 DIP | **Implementado**: seis alineaciones y distribución horizontal/vertical por separación uniforme. No solapa nodos si no hay espacio. |
| 24 | Anclajes/layout adaptable | `anchored_layout` existente; no usado en documento | **Implementado**: cuatro preajustes persistidos y exportados; `WM_SIZE` usa `anchored_layout` y `ChildLayoutBatch`. No es editor de layout jerárquico. |
| 25 | Orden Z | Vector de nodos, sin edición explícita | **Implementado**: traer al frente/enviar al fondo; preserva orden relativo y exporta `SetWindowPos`. |
| 26 | Zoom/pan independiente | Tamaños de lienzo y dock existentes; vista con HWND reales | **Pendiente**: no simular zoom mediante bitmaps escalados, no degradar texto ni hit testing. Requiere viewport DPI independiente y pan. |
| 27 | Guías inteligentes | Snap 4 DIP existente | **Implementado**: snap a bordes/centros de vecinos y guías locales durante movimiento individual. Selección múltiple conserva snap base. |
| 28 | Múltiples ventanas | Un documento/un lienzo; `WindowHeader` existente | **Pendiente**: modelo y editor de varias ventanas. |
| 29 | Menús contextuales/desplegables | `GDIPopup.hpp`, `GDIDropdown.hpp` | **Parcial**: componentes existentes utilizables, editor de jerarquía y elementos de menú pendiente. |
| 30 | OSD y notificaciones | `GDIOsd.hpp`, `GDIToast.hpp`, widgets de notificación | **Parcial**: NotificationCenter y Notice ya en catálogo; diseño y prueba de ventanas flotantes OSD pendientes. |
| 31 | Diálogos y tray | `GDIDialog.hpp`, `GDITray.hpp` | **Pendiente** de editor visual; no duplicar API existentes. |
| 32 | Temas personalizados | `set_window_palette`, `ThemeTokens` | **Parcial**: paleta de motor y cambio claro/oscuro existentes; editor de tokens/temas persistidos pendiente. |
| 33 | Eventos/callbacks | Notificaciones nativas WM_COMMAND/WM_NOTIFY/WM_HSCROLL | **Parcial**: proyecto genera `Events.cpp` separado con IDs, `on_command`, `on_notify`, `on_scroll`. Sin editor visual de lógica/callbacks. |
| 34 | Plantillas | Documento inicial de ejemplo | **Implementado**: plantillas Configuración, Telemetría, Inventario, con historial de deshacer. |
| 35 | Vista interactiva con datos personalizados | Vista real de HWND y ejemplos de `GDIStudioComponents.hpp` | **Parcial**: se conserva; nuevos controles funcionan con datos iniciales de ejemplo. Sin editor de datasets complejos. |
| 36 | Vista previa DPI | Studio adapta al monitor real | **Parcial**: DPI real y exportado; selector de 96/120/144/192 DPI simulado dentro del lienzo pendiente. |

## D. Generador de aplicaciones C++ (37–44)

| # | Requisito | Evidencia en v0.9.7 | Estado en v0.9.8 / trabajo restante |
|---:|---|---|---|
| 37 | Proyecto C++ | `export_design_cpp`: solo interfaz | **Implementado**: `GDIStudioProject.hpp` genera `main.cpp`, `Interface.cpp`, `Events.cpp`, settings, recursos, CMake, CI, README y diseño. Requiere checkout del motor externo. Compilación MSVC pendiente. |
| 38 | Selección automática de módulos | CMake `GDIModules.cmake` | **Parcial**: selección para 14 básicos; `ALL` conservador para tipos avanzados por el adaptador común. Falta reducción fina de cada componente avanzado. |
| 39 | Código generado vs lógica de usuario | Función de interfaz aislada | **Implementado**: archivos separados; exportador rechaza directorio existente, no sobrescribe `Events.cpp`. Regeneración automática en proyecto existente pendiente; exportar C++ aparte. |
| 40 | Generar CMakeLists | CMake del motor existente | **Implementado**: proyecto MSVC x64, C++17, `/MT`, motor estático con `GDI_ENGINE_SOURCE`. |
| 41 | Workflows GitHub Actions | Workflows del motor | **Implementado**: build.yml MSVC x64, submódulos y artefacto. Checkout del motor requerido en `GDIEngine/`. |
| 42 | Recursos/iconos/manifiesto | `GDIStudio.rc`, icono Studio | **Parcial**: RC y manifiesto Win32 asInvoker, Common Controls v6. No se asigna automáticamente el icono de Studio a la app de usuario ni se genera un ICO personalizado. |
| 43 | Configuración INI | Sin helper de configuración del generador | **Implementado**: settings del tema (F6) bajo `%LOCALAPPDATA%\GDIEngineApps\<App>\settings.ini` con APIs Win32. No persistencia automática de valores de hardware. |
| 44 | Compilar portable con MSVC | Workflows existentes y herramientas de build | **Parcial**: configuración y CI para producir ejecutable portable; auditoría nueva compila y lanza proyectos generados con `--smoke`. No se ha ejecutado aquí y no hay botón de compilación local en Studio. |

## E. Diagnóstico y auditoría (45–52)

| # | Requisito | Evidencia en v0.9.7 | Estado en v0.9.8 / trabajo restante |
|---:|---|---|---|
| 45 | Inspector de regiones | `inspect_dirty_region`, `paint_inspector` en `GDIDiagnostics.hpp`, página Rendimiento | **Existente**: reutilizado. No se agregó hook global. |
| 46 | Medición por componente | `PaintMeasurement`, benchmarks de Studio | **Parcial**: infraestructura existente; falta panel de métricas por tipo/instancia, sin instrumentación permanente. |
| 47 | Estadísticas caché DIB/máscaras | `IconWorkspace::stats`, presupuestos DIB fijos | **Implementado**: `paint_cache_stats` por rol, ocupado/límites, valores de DIB mostrados en Rendimiento. No añade muestreo. |
| 48 | Repintados redundantes | `inspect_dirty_region`, pruebas de hover, métricas de pintura | **Parcial**: no hay detector temporal por HWND; conservar invalidación diferencial y usar pruebas existentes. |
| 49 | SSE2 vs escalar | `GDI_ENGINE_SCALAR_COMPOSITION`, `coverage_composition_tests`, `chart_coverage_tests` | **Existente**: pruebas conservadas. No se modificó el compositor SSE2. |
| 50 | Regresión visual | `compare_pixels`, `generation_tests.cpp`: comparación de regiones y cobertura | **Parcial**: pruebas de creación/pintura de catálogo ampliado; faltan baselines visuales completas de ventanas, DPI y temas. |
| 51 | Fugas GDI/USER | `gdi_tests.cpp`, `generation_tests.cpp`, `resource_snapshot` | **Existente/ampliado**: test nuevo de límite cero, liberación diferida y pintura transitoria; catálogo de 63 tipos incluido en estrés. MSVC pendiente. |
| 52 | Tamaño de ejecutables/módulos | `tools/measure-modules.ps1`, audit.yml full/selective, comprobación AMD64 e imports | **Existente**: auditoría de proyectos generados añadida sin cargar el workflow rápido. No hay medición de tamaño/consumo real v0.9.8 aún. |

## Orden de implementación aplicado

1. Inventario y conservación de contratos existentes, especialmente composición SSE2, DIBSection y clipping.
2. Modelos portables de edición, selección, anclajes y formatos; pruebas antes de interfaz.
3. Reutilización de Grid, gauge, dropdown y SmoothStroke en nuevos componentes; catálogo y editor.
4. Generación de proyecto, eventos, recursos y settings; comprobación portable de los textos generados.
5. Presupuesto de caché, diagnóstico y pruebas de recursos.
6. Validación restante: primero MSVC/CTest rápido, después auditoría completa y dos proyectos generados; por último pruebas visuales, consumo y rendimiento real, antes de integrar otras aplicaciones.

## Límites deliberados de la entrega

No se presenta como terminación de los 52 puntos. Los requisitos marcados parcial/pendiente necesitan desarrollo adicional y/o validación. En particular, el modelo aún es plano y el adaptador de componentes avanzados usa datos de ejemplo; no se ha creado un diseñador de servicios, editor de ventanas múltiples, zoom DPI independiente ni composición de capas genérica. El formato de documento 2 lee los documentos v1, pero versiones antiguas de Studio no leen los documentos nuevos. No se cambió el presupuesto máximo histórico ni se forzó AVX/AVX2. La compilación portable no sustituye a la validación del código Win32.
