# Auditoría individual — GDIEngine v0.9.9

Base exacta v0.9.8. Se mantienen los 52 números aprobados. Los estados distinguen código incluido de validación Win32. La evidencia de v0.9.7/v0.9.8 está en la auditoría histórica; esta actualización registra el estado tras revisar y modificar v0.9.8.

## A. Nuevos componentes (1–6)

| # | Requisito | Estado real v0.9.9 |
|---:|---|---|
| 1 | TreeView | Parcial: TreeView existente en catálogo y galería. Faltan iconos/casillas arbitrarios por nodo y árbol de diseño. |
| 2 | Contenedores y paneles | Ampliado: GroupBox, SplitPanel, ScrollPanel y Accordion; API C++ con HWND de contenido y galería. Falta jerarquía padre/hijo persistida en el diseñador y edición de contenido anidado. |
| 3 | Grid avanzado | Parcial: Grid y PropertyGrid ahora visibles en galería. Faltan filtrado general, agrupación de filas y columnas congeladas. |
| 4 | Gráficos científicos | Parcial: gráficos XY/polares accesibles en galería. Faltan ejes múltiples, vectores y bandas de tolerancia. |
| 5 | Dial/RotaryKnob | Implementado previamente: RotaryKnob visible en galería; validación Win32 pendiente. |
| 6 | DatePicker y TimePicker | Ampliado: calendario mensual, selector de fecha, hora e intervalo de fechas; los dos DatePicker del intervalo reutilizan HWND y mantienen el orden. Falta un calendario de intervalo con selección por arrastre, si se requiere. |
## B. Optimización del motor (7–16)

| # | Requisito | Estado real v0.9.9 |
|---:|---|---|
| 7 | Caché de geometrías de gráficos | Parcial: sin nueva caché de geometría; se conserva optimización previa. Requiere benchmark. |
| 8 | Presupuesto configurable de memoria gráfica | Implementado previamente: límites configurables y estadísticas por hilo; sin cambio. |
| 9 | Invalidación diferencial | Parcial: viewport recortado, muestras pintadas cambian por invalidación sin recreación. No se ha auditado cada control. |
| 10 | Recursos al cerrar ventanas | Existente/parcial: RAII, reset y presupuesto existentes; pruebas de ciclo de vida ampliadas. Falta política automática global de cierre de última GUI. |
| 11 | DPI dinámico por monitor | Existente/ampliado: layout utiliza DPI real; falta prueba física multimonitor. |
| 12 | Recorte complejo | Existente: no se alteró recorte regional. |
| 13 | Virtualización | Existente/parcial: Grid virtual; galería crea siete muestras por grupo; falta revisar listas masivas. |
| 14 | Transformaciones 2D | Parcial: pan de lienzo independiente; no API afín general. |
| 15 | Composición de capas transparentes | Parcial: AlphaBlend y DIB existentes; no árbol general de capas. |
| 16 | Estados visuales centralizados | Existente/ampliado: editor de ocho colores semánticos; no rediseño de estados. |
## C. Diseñador profesional (17–36)

| # | Requisito | Estado real v0.9.9 |
|---:|---|---|
| 17 | Inspector especializado | Parcial: PropertyGrid de muestra, campos genéricos, icono y anclajes. Faltan propiedades específicas de todos los tipos. |
| 18 | Selector de iconografía | Parcial: selector de iconos para botón ahora visible; falta galería de todos los catálogos con selección visual y otros tipos. |
| 19 | Árbol jerárquico | Parcial: contenedores reales y grupos, pero documento sigue plano; falta árbol padre/hijo. |
| 20 | Selección múltiple | Implementado previamente: selección múltiple; menú Selección visible. |
| 21 | Copiar/pegar/duplicar | Implementado previamente: copiar/pegar/duplicar; menú visible. |
| 22 | Agrupar/desagrupar | Implementado previamente: grupos planos; menú visible. |
| 23 | Alinear/distribuir | Implementado previamente: seis alineaciones y dos distribuciones; menú Alinear visible. |
| 24 | Anclajes/layout adaptable | Implementado parcialmente: anclajes disponibles y menú visible; falta layout jerárquico. |
| 25 | Orden Z | Implementado previamente: orden Z; menú Selección visible. |
| 26 | Zoom/pan independiente | Parcial: viewport de lienzo completo y pan horizontal/vertical a DPI real; zoom independiente pendiente. |
| 27 | Guías inteligentes | Implementado previamente: guías inteligentes; no duplicación. |
| 28 | Múltiples ventanas | Pendiente: múltiples ventanas en un mismo documento. |
| 29 | Menús contextuales/desplegables | Parcial: demos existentes de menú y dropdown; editor de elementos/jerarquía pendiente. |
| 30 | OSD y notificaciones | Parcial: demos de OSD y notificaciones existentes en página propia, no editor de servicio. |
| 31 | Diálogos y tray | Parcial: demos existentes de diálogos/tray; no editor visual de servicios. |
| 32 | Temas personalizados | Ampliado: editor de 8 colores semánticos, aplicar/restaurar, guardar/abrir `.gditheme`, exportar C++. Falta tipografía/métricas por tema y vincular paleta al documento/proyecto. |
| 33 | Eventos/callbacks | Parcial: código de eventos separado y registro de eventos en galería. Falta editor visual de callbacks. |
| 34 | Plantillas | Implementado previamente: tres plantillas; botón visible. |
| 35 | Vista interactiva con datos personalizados | Parcial: galería permite editar valor y operar controles reales; faltan datasets persistidos y configurables. |
| 36 | Vista previa DPI | Parcial: DPI real; no simulación de DPI independiente. |
## D. Generador de aplicaciones C++ (37–44)

| # | Requisito | Estado real v0.9.9 |
|---:|---|---|
| 37 | Proyecto C++ | Implementado previamente: exportación de proyectos con los nuevos tipos mediante adaptador común; validación MSVC pendiente. |
| 38 | Selección automática de módulos | Parcial: módulos mínimos para básicos; ALL para tipos avanzados. |
| 39 | Código generado vs lógica de usuario | Implementado previamente: código separado; regeneración en proyecto existente pendiente. |
| 40 | Generar CMakeLists | Implementado previamente: CMake; sin cambio. |
| 41 | Workflows GitHub Actions | Implementado previamente: CI exportada; sin cambio. |
| 42 | Recursos/iconos/manifiesto | Parcial: RC y manifiesto; falta editor/exportador ICO. |
| 43 | Configuración INI | Implementado previamente: INI del tema base en proyectos; archivo de paleta Studio independiente. |
| 44 | Compilar portable con MSVC | Parcial: CI y smoke exportado; no compilación local desde Studio, ni validación MSVC aquí. |
## E. Diagnóstico y auditoría (45–52)

| # | Requisito | Estado real v0.9.9 |
|---:|---|---|
| 45 | Inspector de regiones | Existente: inspector regional; sin duplicación. |
| 46 | Medición por componente | Ampliado: medición de 20 ciclos por categoría de galería; falta medición individual por instancia y distribución temporal. |
| 47 | Estadísticas caché DIB/máscaras | Implementado previamente: estadísticas de caché; sin cambio. |
| 48 | Repintados redundantes | Parcial: invalidación regional conservada; falta detector exhaustivo de repintados redundantes. |
| 49 | SSE2 vs escalar | Existente: equivalencia SSE2/escalar; pruebas portables ejecutadas. |
| 50 | Regresión visual | Parcial: pruebas Win32 ampliadas a 70 tipos, temas y viewport. Faltan baselines visuales completas. |
| 51 | Fugas GDI/USER | Existente/ampliado: estrés de recursos incluye páginas nuevas y controles. Windows pendiente. |
| 52 | Tamaño de ejecutables/módulos | Existente: auditoría de tamaños y módulos; no medición Win32 real de esta versión. |

## Próximas prioridades
1. Compilar con MSVC y ejecutar CTest rápido y auditoría de proyectos. Verificar visualmente galería, contenedores, calendario, temas y diseñador.
2. Modelo jerárquico y ventanas múltiples, con migración de formato y exportación reproducible.
3. Propiedades específicas, editor de eventos, iconografía y servicios.
4. Zoom DPI independiente, ampliaciones de Grid y gráficos científicos.
5. Medición y auditoría real antes de optimizaciones adicionales.

No se han modificado las rutas de producción de composición SSE2, DIBSection o BitBlt. Ningún requisito pendiente se declara terminado.
