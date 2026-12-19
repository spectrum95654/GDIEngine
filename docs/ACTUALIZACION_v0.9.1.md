# GDIEngine v0.9.1 — Repintado regional y estabilidad visual

Base exacta: GDIEngine_v0.9.0_linkfix_source.zip. No se elimina ningún archivo.

## Cambios

- Studio Componentes v0.9, panel y lienzo del diseñador, SegmentedControl, NavigationView, SplitButton y Toolbar: reutilizan `paint_frame` existente, con bitmap temporal limitado al rectángulo delimitador de la región inválida y transferencia GDI final. No se introduce un buffer persistente ni un segundo motor.
- Los segmentos invalidan estados anteriores y nuevos de hover, selección, pulsación y foco interno. Los cambios de tamaño, tema, fuente, habilitación y foco global mantienen invalidación completa cuando corresponde.
- En la demostración de gráficos, zoom/pan invalidan gráfico y contador de muestras, solo al cambiar el viewport. La inspección invalida las líneas y etiquetas anterior y nueva; se limpia al salir con WM_MOUSELEAVE. El gráfico se vuelve a componer bajo el clip; no se cachea el gráfico completo. Las notificaciones y breadcrumb invalidan sus propias regiones.
- El diseñador mueve solo el HWND seleccionado durante arrastre e invalida sus límites anterior y nuevo. Los campos de propiedades se sincronizan al terminar, no en cada movimiento. Los layouts de diseñador, componentes y TagInput reutilizan `ChildLayoutBatch` y/o `LiveLayoutScope`. El diseñador sigue reconstruyendo la vista al cambiar el documento o modo de edición, no durante arrastre.
- `replace_dropdown_items` actualiza las opciones de un dropdown redondeado de manera transaccional, conservando HWND y fuente; admite listas vacías y selección -1. Cierra un popup abierto antes de sustituir opciones; el índice seleccionado se interpreta sobre la lista resultante (ordenada si CBS_SORT). TagInput y CommandPalette reutilizan ese HWND; la paleta omite actualizaciones si las coincidencias no cambian.
- Conserva SSE2, código de composición de cobertura, selección de módulos, GDI puro y arquitectura x64 original. No introduce AVX, timers, hilos ni servicios. No modifica la función `paint_frame`, incluidos sus límites y fallback de dibujo directo en caso de fallo de recursos.

## Validación

- CMake + compilador nativo Linux, `GDI_ENGINE_PORTABLE_TESTS_ONLY=ON`, Release: 29/29 pruebas aprobadas, incluida `coverage_composition` (comparación de composición SSE2 y escalar).
- `generation_tests.cpp` amplía la cobertura Win32: región de hover, identidad HWND de TagInput, sustitución de opciones, 32 ciclos de repintado y temas claro/oscuro, comprobación GDI/USER y comparación RGB de doble búfer regional a origen no nulo. Esas pruebas están pendientes de ejecución en Windows. No se afirma haber compilado los cambios Win32 con MSVC ni haber verificado visualmente el parpadeo.
- Compilar y ejecutar los workflows existentes de Windows; probar GDIStudio en Componentes v0.9 y Diseñador (hover, teclado, zoom/pan, arrastre, cambio de temas y escala 100%). Comparar recursos y tiempos de pintura antes/después bajo las mismas condiciones. Revisar también controles anteriores y aplicaciones consumidoras.
