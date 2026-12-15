> Documento histórico: identificadores actualizados a la nomenclatura v0.8.0; los resultados y fechas corresponden a su versión original.

# LedoGDIEngine v0.7.3 — controles adicionales

By Abel Elias Ledo Amachi. Base: v0.7.2. Windows x64, C++17, Win32/GDI + GlyphCanvas.
El nombre actual se conserva hasta que el autor decida el nuevo. No se añade exportación PNG, WIC, motor externo ni trabajadores residentes. Los 23 módulos opcionales se conservan; las API nuevas deben recompilarse junto al consumidor.

## Controles y pintores incorporados

| # | Módulo | API | Comportamiento y límite |
|---|---|---|---|
| 1 | controls | `create_range_slider`, `get_range_slider`, `set_range_slider` | Dos límites inclusivos; ratón arrastra el más próximo, Espacio cambia el activo, flechas aplican el paso, Inicio/Fin alcanzan un extremo permitido. El ratón utiliza la resolución de píxeles, no el paso de teclado. |
| 2 | controls | `create_segmented`, `segmented_selection`, `set_segmented_selection` | Hasta 64 etiquetas copiadas; navegación con flechas/Inicio/Fin; selección exclusiva. |
| 3 | input | `set_input_validation`, `input_validation`, `paint_validation_message` | Borde y glifo semántico en EDIT; mensaje opcional en área del consumidor. El consumidor decide el resultado de validar. |
| 4 | controls | `create_split_button` | Acción principal y menú secundario GDI; flecha abajo abre el menú. La lista de menús se presta durante toda la vida del control, incluidos los bucles de menú. |
| 5 | controls | `create_toolbar`, `toolbar_enable` | Hasta 64 elementos; un HWND, separadores, iconos opcionales, etiquetas y tooltips copiados; el consumidor decide las acciones. |
| 6 | widgets | `paint_notice`, `notice_close_bounds` | Aviso dentro de una ventana, con glifo, título, texto y X opcional. El consumidor gestiona el clic, foco si necesita accesibilidad y estado de ocultación. |
| 7 | widgets | `paint_state_indicator` | Pintor sin HWND, cinco clases de estado distinguibles por glifo y etiqueta. |
| 8 | widgets | `paint_capacity` | Barra de progreso existente, etiqueta, valor/unidad y umbrales; modo creciente o decreciente (p. ej. batería). Umbrales deben estar en orden de gravedad. |
| 9 | chart | `bar_chart` | Barras verticales u horizontales, etiquetas, cero como base dentro del rango. Hasta 4096 barras; no datos retenidos. |
| 10 | chart | `sparkline` | Minigráfico de una serie prestada, reutiliza `series_pixels`, conserva extremos y huecos; no rellena fondo ni mantiene historial propio. |
| 11 | grid | `create_log_view`, `log_view_filter`, `log_view_refresh`, `log_view_follow_tail`, `log_view_source_row`, `log_view_copy` | Vista virtualizada de registros del consumidor, búsqueda ordinal sin distinguir mayúsculas, máscara de cinco niveles, Ctrl+C/TSV y seguimiento al notificar nuevos datos. |
| 12 | widgets | `paint_info_card` | Tarjeta con icono opcional, título, valor y texto secundario; fuentes prestadas. |

## Integración y recursos

- `controls` depende de `dropdown`, `popup` y ahora `tooltip` (también `scrollbar` transitivamente). Los tres CPP nuevos se registran en los módulos existentes, no se añaden módulos.
- Los controles interactivos se usan exclusivamente en el hilo UI. Cada uno usa un HWND hijo con pintura GDI; no hay temporizadores propios adicionales. Los tooltips reutilizan la implementación basada en eventos de Windows. El selector de rango y el segmentado envían `WM_COMMAND` con `LEDO_GDI_RANGE_CHANGED` y `LEDO_GDI_SEGMENT_CHANGED`; sus setters no notifican. El botón dividido y la barra de herramientas envían `WM_COMMAND/BN_CLICKED` con el ID de la acción, no del HWND de la barra.
- Los pintores de avisos, estado, capacidad y tarjetas no crean ventanas. Deben ser dibujados por el consumidor en su `WM_PAINT`, utilizando su propia fuente y paleta efectiva. El glifo de estado es común a avisos y validación; no se incorpora un segundo renderizador.
- Los registros no se almacenan en la biblioteca. La vista sin filtro no necesita un índice. Al filtrar se recorre la fuente una vez por refresco y se conservan índices de coincidencias (4 bytes por índice en Windows x64, además de capacidad del vector y metadatos); el coste puede crecer linealmente. La reconstrucción puede descartar la selección. El host debe notificar al cambiar el conjunto de datos y limitar su almacenamiento. Los mensajes son de hasta 511 caracteres y la hora de hasta 31. El copiado recorre solo los intervalos seleccionados, se limita a 1 Mi de wchar_t y se ejecuta por acción del usuario. No hay lectura permanente, monitoreo ni escritura a disco.
- Las funciones de dibujo y callbacks deben ser síncronos, no reentrantes y no destruir sus controles durante el dibujo. Los datos del consumidor, callbacks y menús prestados deben permanecer válidos. La accesibilidad completa de controles personalizados sigue pendiente de UI Automation.

## Ejemplos mínimos

```cpp
using namespace ledo_gdi;
HWND range = create_range_slider(parent, 10, {0, 100, 20, 80, 5});
const wchar_t* modes[] = {L"Auto", L"Manual", L"Máximo"};
HWND segmented = create_segmented(parent, 11, modes, 3, 0);
set_input_validation(edit, InputValidation::Warning);
// En WM_PAINT:
paint_capacity(dc, bounds, dpi, theme, font, L"Batería", L"80 %", 80, 0, 100, 25, 10, false);
```

El nuevo `ledo_gdi_extra_catalog.exe` muestra las doce ampliaciones con datos ficticios, acciones de ejemplo, modo oscuro, filtro de registros y copiar/seguimiento. Solo desarrollo; no distribuir con consumidores.

## Validación

- GCC Release (Linux): 20/20 pruebas portables superadas.
- GCC Debug + UBSan (Linux): 20/20 pruebas portables superadas.
- Las pruebas portables cubren extremos INT32 del slider, particiones del selector, umbrales de capacidad, intervalos de selección y manifiesto modular. No compilan ni ejecutan Win32.
- `tests/win32/extras_tests.cpp` añade pruebas de interacción por teclado, acciones, filtrado, validación, pintores y comprobación de balance GDI/USER. No se ha ejecutado aquí. GitHub Actions incorpora el catálogo adicional y una compilación aislada de `controls`.
- Pendientes: MSVC x64 Release/Debug, ejecución de pruebas gráficas, accesibilidad, DPI multimonitor, RAM/CPU y compatibilidad real con aplicaciones. No se declara ausencia de errores en Windows.
