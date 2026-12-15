> Documento histórico: identificadores actualizados a la nomenclatura v0.8.0; los resultados y fechas corresponden a su versión original.

# LedoGDIEngine v0.6.1 — consolidación sobre v0.6.0
By Abel Elias Ledo Amachi · 15/12/2026 · Windows x64 / C++17 / GDI + GlyphCanvas

Candidata de desarrollo, no release certificada. Se mantiene la autoría, el enlace estático y la selección de módulos. No se han migrado consumidores. En Linux se ejecutaron 16/16 pruebas portables Release y 16/16 Debug con GCC UBSan. Los cambios Win32, incluidos los tests nuevos, NO se han compilado con MSVC ni ejecutado en Windows. No se dispone aquí de Windows SDK. No se debe interpretar el resultado portable como garantía de ausencia de errores gráficos.

## API y decisiones de compatibilidad
- `input`: el stepper conserva `attach_numeric_stepper`, `attach_decimal_stepper`, `place_numeric_stepper` y el HWND hermano, pero ya no usa UpDown. Se dibuja con GDI sobre BUTTON y procesa las dos mitades. El timer de 400 ms inicial / 80 ms repetición solo existe durante captura del ratón; se cancela al soltar, perder captura, ocultar, deshabilitar o destruir. Arriba/abajo en EDIT mantienen el acceso por teclado. No hay compatibilidad UDM_*, UDN_DELTAPOS ni accesibilidad semántica de dos botones individuales. `create_search_input` devuelve EDIT con icono; el filtro lo implementa el host mediante EN_CHANGE.
- `widgets`: pestañas GDI sobre geometría/selección de TabControl nativo; los elementos de overflow del sistema pueden seguir visibles. Lista existente conserva ListView, con colores de fondo/texto heredados; no se rompe LVM_*. Expandibles dibujados con GDI, `layout_expandable` calcula y coloca las dos filas, el host reorganiza otras filas. `create_hotkey_input` captura un atajo mediante control nativo, no registra atajos globales. `paint_status` y `paint_progress_ring` son pintores, no ventanas ni animaciones.
- `grid`: nuevo módulo independiente salvo dependencia `scrollbar` (23 módulos opcionales en total). `create_grid` crea una tabla GDI con barras propias, fuente prestada, selección individual, teclado, cabeceras redimensionables, aviso de ordenamiento y texto proporcionado por callback. Copia solo títulos de columnas (máximo 32, 127 caracteres por título), no filas. El callback se invoca solo para las celdas visibles/dañadas, con buffer de 512 caracteres, sin asignación por fila. Debe ser rápido, no lanzar excepciones, no bombear mensajes y no destruir ni modificar la tabla mientras pinta. El host debe conservar el contexto y fuente hasta destruir la tabla. `grid_set_rows`, `grid_select`, `grid_selection`, `grid_set_sort` no notifican; la selección por usuario emite LEDO_GDI_GRID_SELECTION y la cabecera LEDO_GDI_GRID_SORT. El host ordena sus datos y actualiza el indicador; la tabla no ordena ni conserva datos. No es compatible con mensajes LVM_*; no se cambia automáticamente ninguna tabla antigua. Para refrescar datos sin cambiar el recuento: InvalidateRect(hwnd,nullptr,FALSE). Sin accesibilidad UIA específica, selección múltiple ni edición de celda en esta versión.
- `chart`: `series_chart` dibuja hasta 32 series enteras de longitud variable en eje de índices común y permite huecos. Arrays prestados; sin histórico, downsampling ni muestreo propio. Para series muy grandes, el consumidor debe reducir los datos antes de pintar. `temperature_chart` existente se conserva con reducción por pixel. No exporta PNG.
- `split_extent` en `LedoGDIGridModel.hpp` es una función portable de geometría para paneles divididos. No proporciona separador HWND arrastrable.
- `tools/measure-modules.ps1` compila de forma aislada cada módulo y registra tamaño LIB, no el coste de RAM ni el tamaño PE incremental. CI conserva los smoke tests selectivos, añade grid, Debug MSVC, UBSan y auditoría de archivos LIB en ejecución manual. No se ha ejecutado GitHub Actions.

## Seguimiento de los 51 puntos del chat
C = código incorporado (Win32 por validar); P = parcial, V = validación externa pendiente; D = sin implementar/diferido. No se declara cerrado ningún punto Win32 solamente por pasar las pruebas portables.

| N.º | Estado | Evidencia y pendiente |
|---:|:---:|---|
|1|C|Stepper propio sin UpDown; prueba de clase BUTTON y BM_CLICK preparada. Validar pulsación mantenida y accesibilidad.|
|2|P|Pintor de pestañas GDI, geometría e interacción nativas; overflow no sustituido.|
|3|C|Grid nuevo con scrollbars propias, no reemplaza ListView anterior.|
|4|C|Grid pinta flecha de orden y notifica al host.|
|5|P|layout_expandable dispone dos filas; layout de hermanos lo gestiona el host.|
|6|D|Selector múltiple desplegable no realizado; se conserva lista múltiple nativa.|
|7|D|Submenús siguen en un mismo panel; cascada lateral sin implementar.|
|8|P|Paletas para grid, tabs, expandible, fondo de listas; estilos nativos y otros pintores por revisar.|
|9|P|Stepper hover/pressed, tabs selección/foco, expandible estado; faltan estados comunes de todos los controles.|
|10|P|Revisión de las asignaciones en input, grid, iconos, widgets; no hay perfil de heap completo.|
|11|P|Grid reserva columnas reales, sin almacenar filas; falta medir memoria de instancias.|
|12|P|Tests Win32 de recursos ampliados; no ejecutados.|
|13|P|Se reutilizan stock objects en grid; pens de ring/chart temporales y restaurados; perfil de recursos pendiente.|
|14|P|Grid invalida filas anterior/nueva si no cambia scroll, ScrollBar no reposiciona geometría idéntica. Otros pintores pendientes.|
|15|P|Grid pinta directo al HDC sin DIB; no se revisó toda la ruta de iconos con mediciones.|
|16|P|Pintores comunes para grid, scrollbars, campos y pestañas; quedan geometrías históricas.|
|17|P|Script aislado para los 23 módulos (tamaño LIB); coste PE/RAM por módulo pendiente.|
|18|V|REF/ICF/LTCG conservados; inspeccionar mapas PE de CI.|
|19|V|Medir benchmark y aplicaciones reales en Windows.|
|20|V|Medir apertura/cierre en Windows.|
|21|P|Recuperación foco de expandibles y stepper; no se añadió gestor universal.|
|22|P|Grid Up/Down/Home/End/Page y Tab nativo, stepper teclas; falta traversal de todas las ventanas.|
|23|V|100/125/150/175/200% real pendiente.|
|24|V|Grid recalcula en cambios DPI del padre; multimonitor no probado.|
|25|P|Grid, stepper y widgets invalidan por mensajes de tema; falta prueba visual de conjunto.|
|26|V|Windows 10 y 11 no ejecutados.|
|27|V|Múltiples ventanas no ensayadas en Windows.|
|28|P|Destructor del grid, stepper cancela timer, RAII; test real pendiente.|
|29|P|Grid buffer acotado y elipsis; tabs/expandible 511 caracteres; revisar textos extensos.|
|30|D|UIA de controles propios no implementada completamente; semántica nativa conservada en otros.|
|31|P|Grid usa COLOR_HIGHLIGHTTEXT, scrollbars palette efectiva; otros controles necesitan revisión.|
|32|P|Tests GDI/USER y creación/destrucción de grid preparados, no ejecutados.|
|33|V|MSVC x64 Release/Debug configurado en CI; no ejecutado.|
|34|P|Adaptadores Predator siguen módulos opcionales; sin separación adicional hasta tener fuentes consumidoras.|
|35|P|API documentada y se conserva interfaz anterior salvo UDM_*; auditoría histórica pendiente.|
|36|P|Grid usa modelo de geometría portable y scale existente, resto de métricas no unificadas.|
|37|P|Paleta heredada; todavía no se centralizaron todos los estados.|
|38|P|Documentación nueva y matriz, no referencia exhaustiva de toda la API.|
|39|P|Catálogo demuestra grid de 100 000 filas junto a tabla nativa; no incluye todas las variantes ni los pintores nuevos.|
|40|P|Pruebas de píxeles existentes y conteo de recursos ampliado; no regresión visual exhaustiva.|
|41|D|API no congelada; sigue candidata.|
|42|C|Tabla virtualizada (sin almacenar registros), modelo portable probado y test Windows con un millón de filas preparado.|
|43|D|Árbol jerárquico propio no implementado.|
|44|C|create_search_input; filtrado a cargo del host.|
|45|C|create_hotkey_input nativo, captura solamente.|
|46|P|split_extent con tests; separador arrastrable pendiente.|
|47|C|paint_status GDI; host lo integra.|
|48|C|paint_progress_ring GDI; sin animación propia.|
|49|P|Grid puede mostrar propiedades en dos columnas; editor jerárquico no implementado.|
|50|C|series_chart genérico, hasta 32 series; requiere verificación visual y rendimiento.|
|51|D|Exportación PNG no implementada; requiere elegir dependencia/codificador opcional.|

## Verificación reproducible y migración
Linux: `cmake -S . -B build-portable -DLEDO_GDI_PORTABLE_TESTS_ONLY=ON -DCMAKE_BUILD_TYPE=Release`, `cmake --build build-portable`, `ctest --test-dir build-portable --output-on-failure`. Repetir en Debug con `-DCMAKE_CXX_FLAGS="-fsanitize=undefined -fno-sanitize-recover=undefined"`.
Windows: `cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DLEDO_GDI_TESTS=ON`, compilar Release y Debug y ejecutar `ctest --test-dir build -C Release --output-on-failure` (también Debug). Usar catálogo y pruebas de v0.6.0 detalladas en VALIDACION_v0.6.0.md. Probar scroll con un millón de filas, teclado, resize, tema, selección, destruir mientras se mantiene flecha, cambios de DPI. Medir recursos con benchmark y en consumidores reales. Ejecutar `tools/measure-modules.ps1` desde raíz si se desea medir archivos LIB.

PredatorNative, WUHideNative, NativeNV, IGLNative, AJ159APEXControl, EliteHotkeys y GitHub Manager: no se han modificado; faltan sus fuentes actuales. Primero comprobar build MSVC y luego integrar por consumidor con conjunto mínimo de módulos e iconos; el host conserva lógica funcional. No usar UDM_*/UDN_* con el nuevo stepper. No sustituir ListView por grid sin adaptar el contrato de datos y WM_NOTIFY. No se debe distribuir catálogo ni benchmarks con la aplicación final.
