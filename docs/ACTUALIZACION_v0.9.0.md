# GDIEngine v0.9.0 — ampliación unificada

Base: v0.8.47. Biblioteca estática C++17 / Win32 / GDI. Se conserva el catálogo de 200 entradas (127 Glyph, 56 PredatorGlyph, 17 ListGlyph; además de 12 acciones semánticas), sus identificadores, el renderizador y el trazo del 5 %. No se incorporan PNG, SVG de controles, GDI+, Direct2D, WebView ni dependencias externas. Las bibliotecas de sistema adicionales son Advapi32 (preferencia de tema), y las de COM/MSAA/UIA del módulo opcional `accessibility`.

## API y distribución

| Área | API nueva o reutilizada | Módulo |
|---|---|---|
| Switch con iconos | `set_toggle_icons` (mismo HWND y estado) | controls |
| Segmentado con iconos | `set_segment_icon` | controls |
| Navegación vertical y compacta | `create_navigation`, `set_navigation_compact`; notificación de segmento existente | controls |
| Etiquetas de estado, capacidad y estados vacíos | `paint_status_badge`, `paint_segmented_capacity`, `paint_empty_state` | widgets |
| Breadcrumb, historial y avisos | `paint_breadcrumb`, `breadcrumb_hit`, `paint_timeline`, `paint_notification_center`, `notification_hit` | widgets |
| Comparación | `paint_comparison_bar` | widgets |
| Área, circular/anillo, gauge | `area_chart`, `circular_chart`, `gauge_chart` | chart |
| Cursor, referencias, zoom y desplazamiento | `chart_inspection`, `chart_reference`, `ChartViewport` | chart / modelo |
| Radar, heatmap, apilado, histograma | `radar_chart`, `heatmap_chart`, `stacked_chart`, `histogram_chart`, `histogram` | chart / modelo |
| Contraseña y atajos | `create_password_input`, `set_password_visible`, `create_shortcut_input`, `get_shortcut`, `set_shortcut` | input |
| Etiquetas y paleta de comandos | `create_tag_input`, `tag_input_add/remove/values`, `show_command_palette` | composite |
| Contraseña con botón Eye/EyeOff | `create_password_field`, `place_password_field`, `toggle_password_field` | composite |
| Selección múltiple | `create_multi_dropdown`, `multi_dropdown_set/get` (ya existía; ahora demostrado en Studio) | popup |
| Tema personalizado | `set_window_palette`, `clear_window_palette`, `theme_for_window`, `ThemeTokens` | core |
| Tema de sistema | `system_prefers_dark`, `sync_system_theme` (llamar desde eventos del host) | core |
| Accesibilidad | `set_accessible_metadata`, `attach_accessible_choice`, `accessible_value_changed` | accessibility |
| Diagnóstico | `resource_snapshot`, `PaintMeasurement`, `inspect_dirty_region`, `paint_inspector`, `compare_pixels` | diagnostics / modelo |
| Layout adaptable, paneles y localización | `responsive_grid`, `DockLayoutModel`, `save_dock/load_dock`, `Localization` | modelo |
| Transiciones | `AnimationController`, `set_transition_animation` | scheduler existente |
| Diseñador | `DesignDocument`, `DesignHistory`, `export_design_cpp` y página Studio | Studio únicamente |

`GDIVisualModels.hpp` contiene modelos C++17 sin Win32. `GDIStudioModel.hpp` contiene el modelo documental del diseñador y se incluye solo donde se necesita. Los controles y gráficos existentes siguen disponibles.

### Módulos opcionales

`composite` depende de `controls`, `input`, `action_buttons` y `list_icons` (requiere Eye y EyeOff en catálogos selectivos). `diagnostics` es independiente de esos módulos. `accessibility` utiliza `oleacc`, `ole32`, `oleaut32`, `uuid`, `uiautomationcore` y `comctl32`, únicamente bibliotecas nativas de Windows. El resto del motor conserva sus dependencias modulares.

```cmake
set(GDI_ENGINE_MODULES "chart;widgets;composite;diagnostics;accessibility" CACHE STRING "" FORCE)
add_subdirectory(GDIEngine)
target_link_libraries(MiApp PRIVATE GDIEngine)
```

### Ejemplos breves

```cpp
HWND toggle = gdi_engine::create_toggle(parent, 100, L"Red", true);
gdi_engine::set_toggle_icons(toggle, gdi_engine::Glyph::Wifi, gdi_engine::Glyph::WifiOff);

const wchar_t* labels[] = {L"General", L"Audio", L"Pantalla"};
HWND nav = gdi_engine::create_navigation(parent, 101, labels, 3, 0);
gdi_engine::set_navigation_compact(nav, false);

auto theme = gdi_engine::window_theme(false);
theme.accent = RGB(35, 132, 195);
theme.selected = gdi_engine::mix_color(theme.surface, theme.accent, 20);
gdi_engine::set_window_palette(parent, theme);
```

Los nuevos gráficos reciben datos del host y se dibujan dentro de un `HDC` prestado; no consultan hardware ni conservan historiales propios. `ChartViewport` modifica únicamente el intervalo de inspección. Los widgets de dibujo no crean HWND; el host gestiona acciones y estado. Los controles compuestos conservan la propiedad HWND nativa y emiten eventos, sin hooks globales.

### Accesibilidad y rendimiento

Los controles nativos siguen usando sus proveedores de Windows. El módulo adicional ofrece anotación MSAA y un proveedor UIA con patrón Value para selectores de una opción; el host inicializa COM y notifica cambios. No equivale a una implementación completa de fragmentos UIA para cada elemento virtual de tablas/árboles. El alto contraste del sistema prevalece sobre la paleta personalizada. Los tokens de dimensiones se entregan al host; no se alteran automáticamente todas las métricas históricas.

Las transiciones comparten el temporizador que ya usan los indicadores animados; cada transición tiene un vencimiento y una región de repintado, independiente de la ranura de carga. El diagnóstico se consulta bajo demanda. No hay un nuevo muestreo periódico ni servicios residentes.
