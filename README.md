# GDIEngine

**Motor gráfico nativo modular para Windows x64** · C++17 · Win32/GDI · biblioteca estática

Por Abel Elias Ledo Amachi.

GDIEngine permite construir interfaces compactas de configuración, administración de hardware, inventario y visualización de datos. Puede utilizarse directamente desde C++ sin GDIStudio, sin frameworks web y sin procesos auxiliares. GDIStudio es una herramienta de desarrollo opcional, no una dependencia de ejecución.

Versión **0.9.11 de desarrollo**. Las 32 pruebas portables pasan; los cambios Win32 de esta revisión necesitan validación con MSVC y Windows.

## Referencia para programadores

| Recurso | Contenido |
|---|---|
| [Catálogo técnico HTML](docs/catalogo/GDIEngine_v0.9.11_catalogo.html) | 70 tipos del diseñador, 213 iconos, esquemas, dimensiones, eventos, propiedades, módulos y cabeceras. Abrir localmente en el navegador. |
| [Catálogo MHTML](docs/catalogo/GDIEngine_v0.9.11_catalogo.mhtml) | La misma referencia en un archivo web archivado, sin conexión. |
| [Inventario JSON](docs/catalogo/inventario.json) | Datos estructurados para herramientas, editores y asistentes de programación. |
| [API pública](include/) | Cabeceras C++ exactas; fuente normativa de la API. |
| [Ejemplos](examples/) | Catálogos y demostraciones reales de los controles. |
| [Cambios](CHANGELOG.md) / [Auditoría](docs/AUDITORIA_v0.9.11_PENDIENTES.md) | Historial y estado de desarrollo, separados de esta guía. |

Las imágenes de documentación son representaciones SVG de las geometrías de iconos y esquemas de controles, no capturas de la aplicación Windows. Los tamaños recomendados no son necesariamente restricciones de la API. Se expresan en DIP a 96 DPI salvo indicación distinta.

## Qué ofrece

- Botones, switches, controles segmentados, sliders, entradas, selectores y listas con estética coherente; temas claro y oscuro y métricas compartidas.
- Grid virtual, selección, edición, columnas congeladas, TreeView, tablas de propiedades, filtros y agrupación mediante proveedores de datos.
- Gráficos de líneas, barras, históricos, dispersión, gráficos científicos, curvas, indicadores y componentes de visualización.
- Contenedores, anclajes, navegación, encabezados, marcos, menús, diálogos, OSD, notificaciones y bandeja del sistema.
- GlyphCanvas, cuatro familias de iconografía vectorial, primitivas de dibujo, superficies DIB, transformaciones y composición de capas.
- Diagnóstico y accesibilidad opcionales. El host conserva la lógica de negocio y la comunicación con hardware.

## Compilar el motor

Requisitos: Windows 10/11 x64, Visual Studio 2022 con herramientas C++, SDK Windows y CMake 3.21 o superior.

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target GDIEngine
```

Para compilar GDIStudio, añadir `-DGDI_ENGINE_BUILD_STUDIO=ON` al configurar y compilar el target `GDIStudio`. También se puede generar su distribución portable mediante `tools/build-studio-portable.ps1`.

## Integrar en tu aplicación sin GDIStudio

Suponiendo que `GDIEngine/` contiene este repositorio, y `main.cpp` es el punto de entrada de una aplicación Win32:

```cmake
cmake_minimum_required(VERSION 3.21)
project(MiAplicacion LANGUAGES CXX)
set(GDI_ENGINE_MODULES "action_buttons;controls;window" CACHE STRING "Módulos necesarios")
add_subdirectory(GDIEngine)
add_executable(MiAplicacion WIN32 main.cpp)
target_link_libraries(MiAplicacion PRIVATE GDIEngine)
target_compile_features(MiAplicacion PRIVATE cxx_std_17)
set_property(TARGET MiAplicacion PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
```

Ejemplo de creación de controles dentro de `WM_CREATE` o de tu función de inicialización. `parent` es una ventana Win32 ya creada; las posiciones finales se asignan en píxeles.

```cpp
#include "GDIAction.hpp"
#include "GDIControls.hpp"
#include "GDIWindow.hpp"
using namespace gdi_engine;

void crear_interfaz(HWND parent) {
    set_window_theme(parent, true);
    track_gui_lifetime(parent); // ventana principal, hilo de UI
    const auto dpi = window_dpi(parent);
    ActionPresentation p;
    p.custom_glyph = Glyph::Save;
    HWND save = create_action_button(parent, 101, L"Guardar", p);
    HWND slider = create_slider(parent, 102, 0, 100, 50);
    HWND toggle = create_toggle(parent, 103, L"Activar", true);
    if (save) MoveWindow(save, scale(12,dpi), scale(12,dpi),
                         scale(110,dpi), scale(32,dpi), TRUE);
    if (slider) MoveWindow(slider, scale(12,dpi), scale(52,dpi),
                           scale(220,dpi), scale(28,dpi), TRUE);
    if (toggle) MoveWindow(toggle, scale(12,dpi), scale(88,dpi),
                           scale(180,dpi), scale(28,dpi), TRUE);
}
```

En tu `WndProc`, recibe `WM_COMMAND` / `BN_CLICKED` para el botón y el switch; usa `toggle_value()` para consultar el estado del switch. El slider notifica `WM_HSCROLL`; consulta `slider_value(reinterpret_cast<HWND>(lParam))` tras identificar su HWND. Inicializa Common Controls y la conciencia DPI Per Monitor V2 antes de crear ventanas. Recalcula el layout en `WM_SIZE` y `WM_DPICHANGED`; procesa teclado con `route_keyboard()` cuando corresponda. El ejemplo muestra la integración de controles, no un programa independiente completo.

### Dibujo directo

En una rutina de pintura que ya tenga un `HDC` y colores apropiados, dibuja un icono por su símbolo, sin cargar archivos de imagen:

```cpp
#include "GDIEngine.hpp"
// Coordenadas del centro y tamaño en píxeles físicos.
gdi_engine::draw_ui_glyph(dc, 24, 24, 16,
    gdi_engine::Glyph::Save, RGB(240,240,240), RGB(27,29,32));
```

Consulta el catálogo para elegir icono, familia, dimensiones, cabecera y módulo. Los controles `HWND` y las funciones `paint_*` no son intercambiables: las segundas dibujan sobre un HDC y el host gestiona interacción y geometría.

## Arquitectura y consumo

El núcleo se enlaza estáticamente y permite selección de 26 módulos opcionales mediante `GDI_ENGINE_MODULES` (`ALL`, `NONE` o lista separada por `;`). CMake resuelve dependencias en [GDIModules.cmake](cmake/GDIModules.cmake). Se pueden seleccionar también `GDI_ENGINE_BASIC_GLYPHS`, `GDI_ENGINE_PREDATOR_GLYPHS`, `GDI_ENGINE_LIST_GLYPHS` y `GDI_ENGINE_ACTION_GLYPHS`. Algunos módulos requieren iconos concretos o familias completas. Para el selector de color, habilitar RC en el consumidor y llamar a `gdi_engine_enable_color_picker(MiAplicacion)`.

GDI puro, GlyphCanvas, DIBSection reutilizables y BitBlt; optimizaciones SSE2, sin AVX obligatorio, Direct2D, GDI+, WIC, DirectWrite, .NET, Electron o WebView2. No añade servicios ni procesos residentes. Los controles pueden utilizar temporizadores mientras se muestran o interactúan. Las opciones de Studio y pruebas están desactivadas por defecto. El HTML de documentación no se incorpora al binario ni añade una dependencia web.

### Convenciones de integración

- Crear, manipular y destruir HWND en su hilo de UI. Los datos, callbacks, fuentes y contextos prestados deben sobrevivir a su uso, conforme a cada cabecera.
- Usar las métricas del motor: Segoe UI Regular de 12 DIP, escalado DPI, temas y estados de foco, hover y deshabilitado coherentes. No imponer medidas recomendadas cuando el control requiere otra geometría.
- Registrar ventanas principales con `track_gui_lifetime()` o utilizar la integración del encabezado/marco. La última ventana registrada libera las superficies de pintura retenidas del hilo; las cachés de propiedad del llamador requieren su propia liberación.
- Verificar valores de retorno y gestionar errores de creación. Preferir notificaciones y cambios reales de estado frente a polling. No presupone que todos los setters emitan eventos.
- Las APIs evolucionan; recompilar consumidores y usar los nombres simbólicos de las notificaciones, no números fijos.

## Pruebas y mantenimiento

```powershell
cmake -S . -B build-test -G "Visual Studio 17 2022" -A x64 -DGDI_ENGINE_TESTS=ON -DGDI_ENGINE_BUILD_STUDIO=ON
cmake --build build-test --config Release
ctest --test-dir build-test -C Release --output-on-failure
```

Validación de modelos en cualquier plataforma con compilador C++17:

```sh
cmake -S . -B build-portable -DGDI_ENGINE_PORTABLE_TESTS_ONLY=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-portable
ctest --test-dir build-portable --output-on-failure
```

Para regenerar el catálogo, ejecutar `python tools/build_catalog.py` con Python 3 y un compilador C++17 accesible como `c++` (por ejemplo en Linux). Los consumidores del motor no necesitan Python. Las descripciones curadas residen en `tools/catalog_components.tsv`; la generación comprueba la correspondencia con los tipos del diseñador y extrae las cabeceras del código actual.

## Estructura

`include/`: API pública (excepto auxiliares internos `detail/`); `src/core/`, `src/controls/`, `src/graphics/`, `src/desktop/`: implementación; `src/adapters/`: extensiones Predator y listas; `cmake/`: selección de módulos; `examples/`: demostraciones y Studio; `tests/`: pruebas; `docs/`: catálogo y auditorías; `tools/`: utilidades; `.github/workflows/`: CI.
