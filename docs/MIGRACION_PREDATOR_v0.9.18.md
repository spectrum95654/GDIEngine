# GDIEngine v0.9.18 — auditoría y preparación de migración de PredatorNative

Base: ZIP GDIEngine v0.9.17 y PredatorNative v0.6.11. Esta versión prepara las APIs del motor; no modifica PredatorNative ni publica commits en GitHub. La arquitectura sigue siendo GDI + SSE2 + DIBSection reutilizable + BitBlt, C++17 x64, módulos estáticos. No se introducen nuevas dependencias de sistema, hilos, timers ni cachés globales.

## Auditoría de los nueve puntos

| Punto | Auditoría y resultado del motor |
|---|---|
| 1. Valores bloqueados | `cpu_energy.hpp::paint_locked` contiene dos paletas locales. `readonly_value_colors` y `paint_readonly_value` trasladan las dos paletas al motor, con estado neutro y alto contraste. `paint_status_badge` y el nuevo pintor comparten la composición interna y el mismo marco redondeado. |
| 2. Fila compuesta | `advanced_audio.hpp::Popup` crea dos HWND y dibuja icono/etiqueta/valor. `create_slider_row`, `slider_row_layout`, `layout_slider_row`, `paint_slider_row` reutilizan slider, botón y primitivas existentes. |
| 3. Actualización | `set_slider`, `apply_layout`, `ChildLayoutBatch`, `LiveLayoutScope` ya existen. Añadidos setters idempotentes de texto, visibilidad y habilitación y `sync_native_slider` para conservar la captura. |
| 4. Lista dinámica | `ListMetrics`, `ListSelection` y `ScrollBar` ya existen; `reconcile_list_rows` añade un plan por claves para conservar orden, índices reutilizables, ancla y foco. El host aplica el plan a sus HWND y datos; no hay un segundo control de lista. |
| 5. HICON | `IconOwner` libera únicamente iconos propios con DestroyIcon. `paint_native_icon` centraliza la composición nativa ya utilizada por header y toast. El consumidor obtiene y conserva sus iconos según su política; no se añade shell32 al motor ni se hace una caché global. |
| 6. Tarjetas | `paint_card`, `paint_info_card`, `layout_card_content` ya cubren composición. Se evita ShowWindow redundante en `layout_card_content`. No se duplica el pintor. |
| 7. Créditos | `show_about_popup` reutiliza `show_popup_panel`, el botón Close y DrawContext. Configurable con título, líneas, roles de color, icono HICON prestado o pintor vectorial. |
| 8. Información compacta | `attach_painted_label` existente permite SS_CENTER y texto secundario. Ahora puede actualizarse con `set_native_text` sin repintar si no cambia. No se crea un widget PCM específico. |
| 9. dark_ui.hpp | Se mantiene como adaptador del consumidor por ahora. Usar directamente GDINativeHost, GDIWidgets y GDIComposite al migrar. No eliminar adaptadores sin verificar referencias. |

## Integración posterior en PredatorNative

Añadir `composite` al valor de `GDI_ENGINE_MODULES` en el CMake del consumidor (ya tiene controls/input/action_buttons/list_icons). No es obligatorio para consumidores que solo utilicen las APIs de modelo, paleta o etiquetas. Mantener el catálogo selectivo; el módulo composite usa los glyphs Eye/EyeOff de list_icons. No introducir nuevos iconos si los que ya existen bastan.

```cpp
// Celdas: el consumidor decide si el valor está bloqueado y por qué.
const auto kind = live ? gdi_engine::ReadonlyValueKind::Dynamic
                       : gdi_engine::ReadonlyValueKind::Preset;
gdi_engine::paint_readonly_value(dc, r, dpi, theme, font, value, kind, dark);
auto ink = gdi_engine::readonly_value_colors(theme, dark, kind).ink;
```

- Mezclador: las dimensiones por defecto de `slider_row_layout` reproducen la fila original a 96 DPI (alto de fila del host 56 DIP, etiqueta 22, acción 30×28, slider alto 26, valor ancho 54 y reserva derecha 15). Conservar IDs 100+i y 200+i. Crear una vez por slot. Obtener la geometría a partir de los límites físicos de cada fila; mantener captura y accesibilidad con los HWND existentes. El host conserva los nombres de acciones y su estado. `paint_slider_row` pinta solo icono, etiqueta y valor; el host pinta el fondo y los HWND pintan sus controles. No reintroducir un pintor duplicado.
- Reconciliación: dar claves de identidad únicas de las filas visuales y del nuevo snapshot al modelo; `incoming[i]` indica qué elemento de la nueva colección debe mostrarse, `previous[i]` qué fila visual existente es reutilizable. `no_list_row` indica ausencia. Usar `anchor` para recuperar el primer elemento visible y `focus` para conservar la identidad enfocada cuando existe; el host conserva el desplazamiento interno en píxeles y resuelve cambios de identidad/captura. El modelo no guarda sesiones antiguas ni cambia volúmenes. La ventana de gracia y reanudación de sesiones COM siguen en PredatorNative.
- Iconos: `IconOwner::reset(info.hIcon)` después de obtener un HICON propio; no adoptar iconos LR_SHARED o prestados. Se libera al destruir la fila. El fallback del catálogo sigue disponible. La adquisición por ruta y el momento de liberar iconos son decisiones del consumidor.
- Formato PCM: `attach_painted_label(label,{true})` con STATIC SS_CENTER; `set_native_text` al recibir los datos del endpoint. No trasladar WASAPI, `PKEY_AudioEngine_DeviceFormat`, cálculo de bitrate, ni notificaciones de audio al motor.
- Acerca de: pasar título y líneas del consumidor y un callback vectorial para el emblema de Predator. `AboutLine::size` admite los tres tamaños comunes 11/12/14 DIP (se normaliza a esos tamaños). Probar ajustes de texto a 100/125/150/200% antes de retirar la composición anterior. El popup genérico tiene alto según número de líneas; no se afirma que sea una reproducción pixel a pixel del anterior.
- No cambiar suspensión S0ix, perfiles, ventiladores, WMI/ACPI/HID, licencias ni el controlador privado de sonido espacial. Son responsabilidades de PredatorNative.

## Validación

CMake portable Release con GCC: 36/36 pruebas aprobadas (32 ejecutables de pruebas y 4 pruebas CMake). Incluye el nuevo modelo de filas a varios DPI, claves duplicadas, orden, ancla y foco. Política de APIs de transferencia y SIMD aprobada. Se regeneró inventario HTML/MHTML/JSON a partir de las cabeceras, conservando 70 tipos del diseñador y 213 glifos. Las nuevas APIs se registran como capacidades adicionales, no como nuevos tipos arrastrables de GDIStudio.

`tests/win32/reusable_controls_tests.cpp` queda registrado en las pruebas completas y rápidas Windows. La compilación y ejecución MSVC, la prueba visual, las mediciones de memoria/GDI/USER y el popup real aún requieren Windows. No se han medido mejoras de consumo ni se ha validado la migración de PredatorNative. Ejecutar build.yml y audit.yml tras publicar el código.

## Archivos retirados

Los catálogos HTML y MHTML de v0.9.17 se conservan como referencia histórica en el árbol, para que el ZIP de cambios se pueda aplicar sin eliminar archivos. El README apunta al catálogo v0.9.18; `inventario.json` corresponde únicamente a v0.9.18.
