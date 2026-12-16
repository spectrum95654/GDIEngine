# v0.8.21 — Paleta, foco y encabezado

## Alcance

- 341–346: `ColorPalette` con una ventana para el conjunto, altura lógica 24, separación 4, radio 5, rectángulos por defecto y variantes cuadrada/circular. Selección con check de contraste, sincronización con ColorPicker modal/lateral y Studio RGB. Los valores RGB y los colores del tema no se cambian. El nombre de ventana refleja HEX/RGB seleccionado; tooltip individual aún pendiente.
- 347–352: eliminar llamadas a `DrawFocusRect`, añadir `paint_focus_frame` y `paint_focus_outline`, respetar `UISF_HIDEFOCUS`/`ODS_NOFOCUSRECT`. Borde reforzado de 2 px lógicos hacia dentro, 1 px normal. Variante `FocusStyle::Outer` para pintores que usan `paint_focus_frame` (dentro del rectángulo reservado). Los consumidores que gestionan su bucle de mensajes pueden llamar `update_focus_input(msg)` antes de `IsDialogMessage`/`DispatchMessage`; Studio ya lo hace. Los campos editables conservan indicación de foco y cursor. No se añaden temporizadores ni ventanas para el indicador de foco. Falta verificar todos los controles con teclado, tema oscuro y DPI en Windows; no se declara universalmente cerrada la auditoría.
- 210–219: encabezado común Segoe UI 13 px `FW_NORMAL` en lugar de `FW_SEMIBOLD`; conserva altura 32, icono 30, botones 28×26, radio 6, iconos 16 y créditos anclados.

## Verificación

25 pruebas portables Release y 25 Debug con UBSan superadas en Linux. Pruebas Win32 añadidas/ampliadas para paleta y foco; sin ejecución MSVC en este entorno. No se ha medido todavía el consumo de recursos ni verificado visualmente el resultado en Windows.
