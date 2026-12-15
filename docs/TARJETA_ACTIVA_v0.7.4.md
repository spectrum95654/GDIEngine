> Documento histórico: identificadores actualizados a la nomenclatura v0.8.0; los resultados y fechas corresponden a su versión original.

# v0.7.4 — Tarjeta de perfil activo

Referencia: ZIP `PredatorNative-main (1).zip`, proyecto PredatorNative 0.5.85, `apps/PredatorSettings/hotkeys_panel.hpp` (`Panel::draw`, `profile_card`), `hotkeys_model.hpp` (`layout::card_height`, `power_card`) y `dark_ui.hpp`. La tarjeta original mide 586 × 96 unidades lógicas. No se ha modificado el proyecto de referencia.

## Composición y API

- `LedoGDIActiveCardLayout.hpp`: geometría portable, sin almacenamiento dinámico; conserva las coordenadas originales a 586 × 96 y 96 DPI. Distribuye proporcionalmente las posiciones cuando cambia el ancho o alto; limita iconos a sus espacios. En dimensiones pequeñas el texto se trunca, no se promete legibilidad. Se recomienda 586 × 96 unidades lógicas.
- `LedoGDIWidgets.hpp`: `ActiveCardData` y `paint_active_card`, pintor universal en el módulo `widgets`. Seis posiciones para iconos (perfil, fuente, nivel y tres métricas), textos opcionales y fuentes prestadas. `available=false` dibuja una tarjeta neutra con un guion. La función es síncrona; los punteros deben permanecer válidos durante la llamada. El host debe invalidar la región cuando cambien los datos. No hay HWND, temporizador, almacenamiento de datos ni consulta a sensores.
- `LedoGDIPredatorActiveCard.hpp`: adaptador visual inline que reutiliza `draw_predator` y los glifos ya existentes. Usa `widgets` y `predator_icons` (no requiere `predator_widgets`). Seleccionar glifos ProfileEco, ProfileSilent, ProfileBalanced, ProfilePerformance, ProfileTurbo, ExtraAcPlug, ActionBattery, ExtraUsbPd, ExtraBatteryLevel, PowerCpu, PowerCpuBoost y PowerGpu. Los glifos omitidos deliberadamente en CMake no se dibujan.

Ejemplo (fuentes y DC propiedad del consumidor):

```cpp
PredatorActiveCardData data;
data.profile = 2;  // índice visual de Equilibrado; NO el enum del hardware
// El consumidor convierte el enum de PredatorNative con 4 - int(profile).
data.source = CardPowerSource::AC;
data.battery_percent = 80;
data.pl1 = L"—";
data.pl2 = L"—";
data.gpu_reference = L"—";
paint_predator_active_card(dc, bounds, dpi,
    predator_active_card_light_theme(), font, value_font, battery_font, data);
```

Los colores de fondo normal, tarjeta activa, borde, texto, icono de perfil y separador coinciden con la referencia clara. Para tema oscuro, pasar `effective_window_theme(true)`; para contraste alto, pasar el tema efectivo del sistema. El tema oscuro es una adaptación nueva, no una reproducción del original. La fuente original es Segoe UI (13/22/20 unidades lógicas); el consumidor suministra las fuentes apropiadas. La iconografía utiliza las geometrías del catálogo Predator existente. La batería desconocida (>100) muestra un guion y un icono sin relleno. Las métricas ausentes muestran un guion. Los textos de origen y perfil se pueden personalizar; las etiquetas de potencia originales son CPU · PL1, CPU · PL2 y GPU · límite ref.

No se portan `power_card()`, tablas de potencia ni lógica WMI/EC: los valores de referencia dependen del perfil y la fuente; el consumidor los determina y entrega. No representan necesariamente potencia instantánea.

## Validación

- Nuevo test portable de geometría, límites y no solapamiento, escalas 100/125/150/175/200 %.
- Nuevo test Win32 de colores, callbacks, estado desconocido y balance GDI/USER tras repintados; registrado en el conjunto completo de CI. Pendiente de ejecutar con MSVC/Windows.
- `ledo_gdi_extra_catalog` presenta una muestra con datos ficticios, sin consultas de hardware. Pendiente de validación visual en Windows.
- No se añaden dependencias, módulos o temporizadores. No se ha aplicado el renombrado del motor porque falta el nuevo nombre.
