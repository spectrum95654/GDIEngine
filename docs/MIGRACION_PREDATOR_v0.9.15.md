# Preparación de la migración PredatorNative — GDIEngine 0.9.15

Base: GDIEngine 0.9.14 y auditoría estática de PredatorNative 0.6.5. Esta entrega modifica solo el motor; no es una versión de PredatorNative.

## Puntos aprobados 1 y 2

| Punto | Resolución en el motor | Integración pendiente en PredatorNative |
|---|---|---|
| 1.1 | `ActionPresentation::trailing_painter`, `trailing_size`, `action_trailing_layout`; se reutilizan `PredatorGlyph::ExtraChevronDown/Up` | Retirar los caracteres de los botones Batería/Preferencias; mantener el estado de expansión en el consumidor |
| 1.2 | `show_dialog` ya disponible | Activar módulo `dialog`; mantener guardia de foco y confirmación antes de restaurar |
| 1.3 | `show_standalone_dialog` nuevo, propietario temporal invisible y destruido al retornar | Seleccionar `show_dialog` con propietario válido o API autónoma; comprobar `Failed` y estrategia de aviso de fallo de creación |
| 1.4 | No requiere cambio: iconos de identidad de Windows y controles GDIEngine | Conservar iconos reales de aplicaciones y fallback del motor |
| 2 | `create_action_button`, `set_action_presentation` ya disponibles; nuevo adaptador `predator_action_icon` | Migrar los 13 HWND de `dark_ui::action_button`; preservar IDs, fuente, geometría, estados y lógica; retirar `action_proc` al eliminar usos |

El botón secundario es decorativo, sin segundo evento. No desplaza el icono hacia fuera de su zona ni introduce control hijo, temporizador ni geometría duplicada. Su región se reserva antes del layout principal; no se aplica a botones `sample_color`. El host decide si está expandido. La fábrica de botones mantiene `BN_CLICKED` y gestiona el pintado por `paint_region`; la iconografía sigue la ruta existente de caché, SSE2 y BitBlt. El adaptador de Predator solo requiere `predator_icons` y sus glifos seleccionados, sin dependencia inversa desde `action_buttons`.

```cpp
#include <GDIAction.hpp>
#include <GDIPredator.hpp>
using namespace gdi_engine;
ActionPresentation p{};
p.painter = predator_action_icon<PredatorGlyph::ActionBattery>;
p.trailing_painter = predator_action_icon<PredatorGlyph::ExtraChevronDown>;
HWND button = create_action_button(parent, id, L"Batería", p);
// Comprobar button y colocar con las dimensiones originales del consumidor.
// Al expandir:
p.trailing_painter = predator_action_icon<PredatorGlyph::ExtraChevronUp>;
set_action_presentation(button, p);
```

```cpp
#include <GDIDialog.hpp>
using namespace gdi_engine;
DialogConfig cfg{L"PredatorNative", L"", L"No se completó la operación.", DialogKind::Error};
auto result = show_standalone_dialog(cfg); // tema del sistema, o bool explícito
// Comprobar result == DialogResult::Failed.
```

`show_dialog(nullptr, cfg)` conserva su contrato anterior de fallo. La nueva API crea una ventana propietaria nativa temporal de 1×1, no visible, en el centro del área útil del monitor del cursor; la modalidad y el dibujo siguen siendo los del diálogo existente. No llamar desde un hilo ajeno a la interfaz. El diálogo no incorpora un backend nuevo.

## Alcance restante

La revisión de los puntos 3–16 no se considera completada. En particular, `thermal_panel.hpp` contiene `graph_proc` y usa `draw_thermal_curves`; comparar eventos, selección, marcadores y validación con `create_curve_editor` antes de sustituirlo. `calibration_dialog.hpp` ya usa `show_popup_panel` y `create_action_button`; su secuencia de confirmaciones independientes protege una operación concreta y no se debe sustituir por una confirmación simple. Los tamaños 12/22 ya existen en `GDIVisualMetrics.hpp` y el tamaño 20 puede seguir siendo una decisión del consumidor si no es una métrica común. Separar la lógica del hardware del layout visual; no trasladar WMI, HID, calibración, curvas de control ni configuración a GDIEngine.

## Validación

- Compilación CMake Release portable y 35/35 CTest, incluida política de renderizado de producción. Prueba portable de región secundaria a 96/120/144/192 DPI, separación y dimensiones mínimas.
- Nuevos casos Win32 en `action_gdi_tests.cpp` y `theme_tests.cpp` (diferencia de píxeles de cheurones, temas, ciclo de vida, confirmación y error autónomo); pendientes de ejecutar en MSVC/Windows.
- Studio: modo «Icono + texto + cheurón» en Acciones, alternancia al pulsar la muestra; acción Eliminar demuestra el diálogo autónomo sin efectos externos. Pendiente ejecutar Studio.
- Catálogo HTML/MHTML/JSON regenerado; 70 tipos, 213 entradas de iconos, 84 cabeceras raíz y 26 módulos. No se añaden iconos ni módulos redundantes.
- No hay resultados de medición de RAM, rendimiento o validación visual nativa en esta entrega.
