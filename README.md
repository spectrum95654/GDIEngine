# GDIEngine

**Motor gráfico nativo modular para Windows x64** · C++17 · Win32/GDI · biblioteca estática

Por Abel Elias Ledo Amachi.

GDIEngine permite construir interfaces compactas de configuración, administración de hardware, inventario y visualización de datos. Puede utilizarse directamente desde C++ sin GDIStudio, sin frameworks web y sin procesos auxiliares. GDIStudio es una herramienta de desarrollo opcional, no una dependencia de ejecución.

Versión **0.9.29**. [Historial de cambios](CHANGELOG.md).

[AUDITORÍA y migración de PredatorNative v0.6.11](docs/MIGRACION_PREDATOR_v0.9.18.md). Nuevas APIs reutilizables en GDIWidgets, GDIComposite, GDINativeHost, GDIListModel y GDIResources.

## Referencia para programadores

| Recurso | Contenido |
|---|---|
| [Catálogo técnico HTML](docs/catalogo/GDIEngine_v0.9.24_catalogo.html) | 70 tipos del diseñador, 215 entradas de iconografía, 85 cabeceras raíz, esquemas, dimensiones, eventos, propiedades y módulos. Abrir localmente en el navegador. |
| [Catálogo MHTML](docs/catalogo/GDIEngine_v0.9.24_catalogo.mhtml) | La misma referencia en un archivo web archivado, sin conexión. |
| [Inventario JSON](docs/catalogo/inventario.json) | Datos estructurados para herramientas, editores y asistentes de programación. |
| [API pública](include/) | Cabeceras C++ exactas; fuente normativa de la API. |
| [Ejemplos](examples/) | Catálogos y demostraciones reales de los controles. |


Las imágenes de documentación son representaciones SVG de las geometrías de iconos y esquemas de controles, no capturas de la aplicación Windows. Los tamaños recomendados no son necesariamente restricciones de la API. Se expresan en DIP a 96 DPI salvo indicación distinta.

## Características y funcionalidades

| Familia | Capacidades |
|---|---|
| Controles de acción y entrada | Botones con iconos, switches, controles segmentados, sliders, entradas numéricas y de texto, selectores de fecha, intervalo y color. |
| Listas y tablas | Grid virtual, TreeView con iconos y casillas independientes, edición, columnas congeladas, proyección de filtros y grupos, listas y tablas de propiedades. |
| Visualización de datos | Gráficos lineales, barras, históricos, dispersión, curvas, gráficos científicos con múltiples ejes, vectores y bandas, indicadores de progreso. |
| Ventanas y layout | Marcos, encabezados compactos, navegación, contenedores anidados, anclajes, temas claro y oscuro y escalado DPI. |
| Escritorio | Menús, diálogos, OSD de hardware con subtítulos suministrados por el host, notificaciones, bandeja del sistema e iconos reutilizables del Shell de Windows. |
| Dibujo | GlyphCanvas, lienzo de dibujo DIP (`GDICanvas.hpp`), cuatro familias de iconografía vectorial, trazos suavizados, transformaciones afines, composición raster de capas y superficies reutilizables. |
| Integración | Biblioteca estática modular, eventos Win32 y callbacks, diagnóstico y accesibilidad opcionales; lógica de negocio bajo control del consumidor. |
| Diseño opcional | GDIStudio con edición visual, jerarquía de contenedores, referencia de componentes, zoom de 50–200 %, proyectos de hasta 16 ventanas, generación de C++ y asistencia visual de archivos fuente individuales. |

Desde v0.9.29, `GDIShellIcon.hpp` ofrece `ShellIcon` para obtener iconos de archivos o extensiones desde Windows Shell, administrar su propiedad y pintarlos en un `HDC`. `TextToast::show_battery_source` reutiliza el OSD de batería del motor con una etiqueta de origen proporcionada por la aplicación.\n\nDesde v0.9.28, `GDICanvas.hpp` ofrece `PaintCanvas`: primitivas de texto, filas, barras, recuadros, marcos con fondo/cara/borde y encabezados con iconos sobre un HDC, con coordenadas lógicas y escalado DPI. El consumidor conserva los datos, la composición de cada panel y las reglas de presentación específicas del dominio.

Desde v0.9.16, `GDINativeHost.hpp` proporciona adaptadores de HWND nativos, etiquetas con icono (`attach_painted_label`), switches de estado externo y selectores compactos, con pintura DIB reutilizable. `GDICurve.hpp` admite vista alternativa sin edición y previsualización de marcadores desde las curvas. `GDIPredator.hpp` añade la tarjeta de inventario y la navegación Controles (índice 6).

Desde v0.9.15, `ActionPresentation::trailing_painter` permite un segundo icono independiente, y `show_standalone_dialog` muestra diálogos de arranque sin ventana principal. Ver [guía de migración](docs/MIGRACION_PREDATOR_v0.9.15.md).

Cada control dispone de una API específica; consulta el catálogo para sus dimensiones, estados, eventos, propiedades, personalización, requisitos y propiedad de los recursos. No es necesario utilizar GDIStudio para integrar ninguno de los módulos públicos.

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

**Arquitectura obligatoria: GDI + SSE2 + DIBSection reutilizable + BitBlt.**

- GDI para texto, primitivas y geometrías; SSE2 como ruta de composición SIMD de píxeles. Los cálculos geométricos, el muestreo y los residuos de bloques SIMD pueden ser escalares.
- Superficies DIBSection de 32 bits, asignadas bajo demanda y reutilizadas por hilo de UI. Las superficies temporales para tamaños extraordinarios o usos reentrantes no se retienen innecesariamente.
- BitBlt como transferencia raster del motor. No se utilizan rutas de producción StretchBlt, StretchDIBits, SetDIBitsToDevice ni AlphaBlend, ni existe una opción de composición escalar alternativa.
- Sin AVX, AVX2, AVX-512, Direct2D, Direct3D, GDI+, WIC, DirectWrite, .NET, Electron o WebView2 como backend del motor. Los controles nativos del sistema conservan su implementación Win32.
- Sin servicios ni procesos residentes adicionales. Los controles pueden usar temporizadores mientras se muestran o interactúan. Studio y las pruebas son opcionales; el catálogo web no forma parte de la biblioteca.

Las funciones `paint_frame` y `paint_region` informan de fallo si no pueden obtener una superficie compatible; no recurren a pintura directa como alternativa. El consumidor debe tratar el resultado. Las cachés de superficies se asignan bajo demanda: frame hasta 4 MiB, raster hasta 256 KiB y stroke hasta 512 KiB de retención por hilo. No son reservas permanentes.

### Convenciones de integración

- Crear, manipular y destruir HWND en su hilo de UI. Los datos, callbacks, fuentes y contextos prestados deben sobrevivir a su uso, conforme a cada cabecera.
- Usar las métricas del motor: Segoe UI Regular de 12 DIP, escalado DPI, temas y estados de foco, hover y deshabilitado coherentes. No imponer medidas recomendadas cuando el control requiere otra geometría.
- Registrar ventanas principales con `track_gui_lifetime()` o utilizar la integración del encabezado/marco. La última ventana registrada libera las superficies de pintura retenidas y la caché compartida de iconos del hilo; las cachés de propiedad del llamador requieren su propia liberación.
- Verificar valores de retorno y gestionar errores de creación. Preferir notificaciones y cambios reales de estado frente a polling. No presupone que todos los setters emitan eventos.
- Las APIs evolucionan; recompilar consumidores y usar los nombres simbólicos de las notificaciones, no números fijos.

## GDIStudio (opcional)

El diseñador permite editar controles y contenedores, consultar su referencia y seleccionar iconos. El zoom de lienzo conserva las coordenadas lógicas del diseño. Los proyectos multiventana agrupan hasta 16 documentos en un espacio de trabajo y generan interfaces C++ para un ejecutable. Los diseños individuales conservan su formato de documento. La exportación separa interfaces y manejadores de eventos para integrar la lógica de la aplicación.

### Asistencia visual C++

Abre un archivo `.cpp`, `.hpp`, `.h` o `.cxx` desde la página **Asistencia visual C++**. El código continúa siendo la fuente de verdad: el asistente reconoce declaraciones de controles GDIEngine, posiciones literales `place`/`MoveWindow`, asignaciones a miembros, auxiliares locales de layout con firmas reconocidas, geometrías `Box` declarativas y rectángulos `RECT{...}` de pintores conocidos. Muestra geometrías calculadas localmente cuando puede resolverlas y protege los campos no literales. Los bucles canónicos reconocidos se previsualizan sin ejecutarlos; la edición conserva los rangos de código originales. Permite mover y redimensionar, seleccionar varios, alinear, deshacer/rehacer, comparar original y edición, consultar separaciones y simular 96/120/144/192 DPI. La paleta comparte el catálogo del motor y ofrece ejemplos C++; la biblioteca nativa incluye tarjetas Predator y todas las familias de iconos.

El editor solo modifica los literales geométricos identificados; no necesita archivos de diseño ni ejecuta el código importado. Expresiones dinámicas o ambiguas permanecen intactas. Las vistas de datos son muestras interactivas, no la ejecución de la aplicación importada. Consulta la [guía de asistencia visual](docs/ASISTENCIA_VISUAL_CPP.md) para los patrones admitidos y ejemplos de uso.

## Regenerar la referencia

Ejecutar `python tools/build_catalog.py` con Python 3 y un compilador C++17 disponible como `c++`. La herramienta reconstruye HTML, MHTML e inventario JSON a partir de las cabeceras, geometrías de iconos y descripciones de `tools/catalog_components.tsv`. No se necesita Python para utilizar el motor.

## Estructura

`include/`: API pública (excepto auxiliares internos `detail/`); `src/core/`, `src/controls/`, `src/graphics/`, `src/desktop/`: implementación; `src/adapters/`: extensiones Predator y listas; `cmake/`: selección de módulos; `examples/`: demostraciones y Studio; `tests/`: pruebas; `docs/`: catálogo y auditorías; `tools/`: utilidades; `.github/workflows/`: CI.

Desde v0.9.17, las curvas y el historial comparten `thermal_chart_layout` y `thermal_legend_cell` (48/35/24/25 DIP, izquierda/superior/derecha/inferior), con trazos de 2 DIP por defecto.
