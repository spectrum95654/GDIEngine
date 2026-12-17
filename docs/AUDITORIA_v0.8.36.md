# Auditoría y cambios v0.8.36

Base: ZIP GDIEngine v0.8.35. PredatorNative v0.5.85 no se modifica. Se conserva la arquitectura C++/Win32 x64, los módulos selectivos, los OSD originales y el apilamiento de notificaciones.

## Puntos 40–66

| Punto | Evidencia existente / cambio | Estado |
|---|---|---|
| 40 | `GDILayout.hpp`, `GDIWindowLayout.hpp`, WM_DPICHANGED en Studio | Geometría portable probada; monitor real pendiente |
| 41/54 | `GDIResources.hpp` (GdiOwner, PaintScope), `GDIEngine.hpp` (DcState), WM_NCDESTROY de ventanas y pruebas GetGuiResources | Reutilizado; auditoría de fugas dinámica pendiente |
| 43/44 | `examples/studio`, `tests/win32`, `tests/portable`, `audit.yml` | 27 pruebas portátiles aprobadas; MSVC y auditoría visual pendientes |
| 46 | GDIPopup y GDIDropdown ya crean ventanas ocultas, configuran geometría antes de mostrarlas, invalidan filas; ahora usan `paint_frame` | Cambio realizado; comprobar apertura/cierre en Windows |
| 47 | `place` evita geometría idéntica; `WindowHeader::relayout` evita reposicionar botones sin cambios; Studio gestiona WM_SIZE | Mejora localizada, no afirmación de fluidez de todo control |
| 48/49 | `GDIActionModel.hpp`, `GDIWindowLayout.hpp`, `DrawContext::text`, geometría de filas en `GDIPopup` | Reutilizados; comprobar alineación visual de todos los catálogos |
| 50 | `GDIScrollBar` ya compartido por menús, listas, grid y Studio | Sin nuevo scrollbar; validar estados y navegación |
| 51 | `GDIPopup` y `GDIDropdown` ya manejan WM_ACTIVATE, Escape y retorno del foco; `WindowHeader` mantiene foco al ocultar acciones | No se impone cierre al perder foco a todas las apps; depende del anfitrión |
| 52 | `GDIDropdownModel.hpp`, `GDIPopup`, `FloatingNotice::show` limitan emergentes a área útil | Reutilizado; pruebas portátiles de geometría y prueba nativa de anclaje existente |
| 53 | Invalidación localizada de controles, comparación de valores en v0.8.35 y `FloatingNotice::set_progress` | Mejora localizada; sin nueva sincronización permanente |
| 55 | `GDIModules.cmake`, `GDISelection.cmake`, /Gy /Gw /OPT:REF /OPT:ICF /GL /LTCG y auditoría de binarios selectivos | Conservado; tamaño real requiere compilación MSVC |
| 56 | Studio y ventanas emergentes se configuran antes de ShowWindow; doble búfer añadido a menús y notificación | Verificación visual Windows pendiente |
| 57/38/65 | `control_colors` diferencia hover de seleccionado, prioriza deshabilitado y preserva alto contraste; `paint_focus_frame` mantiene contorno interior de 2 px. Cabecera usa paleta común (cerrar conserva rojo). | Mejora del núcleo; auditoría visual de todos los controles especializados pendiente |
| 58 | `menu_step`, WM_GETDLGCODE/WM_KEYDOWN, IsDialogMessage en Studio, foco de teclado visible | Existente; comprobar Tab/Esc/Enter/flechas en Windows |
| 61/62 | Nuevas llamadas `TextToast::show_battery` / `show_als`, ejemplos de Studio; batería reutiliza geometría técnica; sol extraído de catálogo List | Implementado en motor, datos simulados en Studio; conexión al hardware EliteHotkeys pendiente |
| 63 | `FloatingNotice::progress_bounds`, invalidación por región, doble búfer y fast path que solo dibuja la barra. Si se oculta/muestra la barra, se repinta todo porque cambia el espacio del mensaje. | Implementado, confirmar ausencia de parpadeo en Windows |
| 64 | `HeaderConfig::tooltips=false`, Studio no instala tooltips automáticos; API explícita y catálogos de demostración se mantienen. `ToolbarItem::tooltip` no vacío es opt-in. | Implementado; no elimina nombres de botones |
| 66 | 28 DIP, icono 22, botones 26×24, glifos 14, radio 6, gap de contenido 2, `content_top`=30 DIP. | Implementado; pruebas geométricas. Frente al estándar de 32+8 libera 10 DIP. Studio tenía márgenes previos menores y variables, por lo que el desplazamiento visible no es idéntico en todas sus páginas. Diálogos conservan margen de lectura propio. |

## Validación y límites

- CMake `-DGDI_ENGINE_PORTABLE_TESTS_ONLY=ON -DCMAKE_BUILD_TYPE=Release`: 27/27 pruebas aprobadas.
- Se actualizan pruebas de geometría de cabecera y diálogos; se añaden comprobaciones Win32 para estados, OSD y región inválida de progreso.
- No hay compilador MSVC/Windows en el entorno de trabajo. No se ha generado ni ejecutado GDIStudio.exe ni se han medido RAM, CPU, tamaño del binario o fugas reales. Ejecutar build.yml/audit.yml y confirmar visualmente el resultado antes de cerrar los puntos.
- No se han incorporado módulos, dependencias, temporizadores permanentes ni procesos residentes nuevos.
