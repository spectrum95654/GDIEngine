# v0.8.19 — Panel anclado, esquinas, centrado y carga

Base exacta: ZIP de código fuente v0.8.18. No se elimina ningún archivo, módulo o icono.

## Cambios

- 215–219: `NoticePosition::Anchored`, `FloatingNoticeConfig::anchor` y logo opcional. Studio abre Acerca de junto al botón, con flecha y elección arriba/abajo según el área de trabajo. Cierre al desactivar el panel, Escape, nuevo clic o mover/redimensionar Studio. El resto de notificaciones mantiene su API. Pendiente validar foco/clic fuera y DPI reales.
- 319–323: `smooth_controls::rounded_frame` compone relleno/borde con cuatro esquinas muestreadas y respeta la región de recorte. Se utiliza en ComboBox cerrado, botones comunes y notificación flotante. Flecha del ComboBox centrada en caja de 28 px, trazado simétrico de GlyphCanvas, inversión al abrir, hover/foco/disabled. El marco de los popups de opciones sigue usando el recorte regional previo: falta auditar todas las esquinas y todos los controles. 324 requiere comprobación visual Win32 a 96/120/144/192 DPI.
- Centrado: pruebas geométricas de caja del icono del encabezado a 96/120/144/192 DPI, con tolerancia de un píxel por redondeo. El símbolo minimizar usa el eje vertical central. No implica que todos los 122 iconos tengan centrado óptico perfecto; falta revisión visual de la captura más reciente.
- 325–328, 330–333: `LedoGDILoading.hpp` (módulo opcional `action_buttons`), seis variantes, grosor, FPS, periodo y dirección; tamaño/color mediante rectángulo y tinta. `ActionPresentation::loading` sustituye temporalmente el icono, manteniendo las dimensiones del HWND. El texto es opcional por la API existente. Temporizador único por hilo de interfaz para los destinos registrados y visibles, se cancela al quitar el último o al detectar que ninguno es visible. Reanudación por pintura/visibilidad; sin hilo ni HWND adicionales. La frecuencia real depende del sistema. La pintura directa no tiene efectos sobre el temporizador; el botón creado por la factoría gestiona el registro. Reutiliza el rasterizador del anillo y raster final en tamaño pequeño. 329: disponible API de dibujo/registro genérica, falta integración automática específica en campos, encabezados y paneles. 334: demo en página Progreso y pruebas preparadas, falta medir rendimiento real.
- Se conserva el arreglo de arrastre anterior. Los pendientes históricos de DataGrid, paneles, navegación, inspector/diseñador y auditoría general no se declaran cerrados.

## Validación

GCC Release: 24/24. GCC Debug con UBSan: 24/24. Se añadieron pruebas de fase de carga, posición de popup y centrado geométrico; se ampliaron `action_gdi` y `desktop` para las rutas Win32. No se ha ejecutado MSVC ni se ha medido CPU/GDI/USER/working set de esta versión. No se garantiza todavía la estabilidad visual en Windows.

## Ejemplo

```cpp
ActionPresentation a;
a.custom_glyph = Glyph::Refresh;
a.layout.icon_size = 20;
a.loading = true;
a.loading_style.shape = LoadingShape::Arc;
a.loading_style.fps = 30;
set_action_presentation(button, a);
// Al terminar:
a.loading = false;
set_action_presentation(button, a);
```

Para pintar en un control existente se puede usar `paint_loading_indicator` y registrar su rectángulo mediante `set_loading_animation`. Cada destino HWND admite un rectángulo activo. Las aplicaciones definen el estado de la operación real; el motor no realiza trabajo en segundo plano.
