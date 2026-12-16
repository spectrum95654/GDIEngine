# LedoGDIEngine v0.8.21 — motor gráfico nativo

**By Abel Elias Ledo Amachi** · C++17 · Windows x64 (MSVC) · Win32/GDI + GlyphCanvas · biblioteca estática.

Motor gráfico modular para aplicaciones nativas de configuración y administración de hardware. Mantiene los 23 módulos opcionales y la selección de iconos de v0.7.0. No incorpora exportación PNG, WIC, GDI+, Direct2D, DirectWrite, .NET, Electron ni WebView2. No añade servicios, procesos residentes ni polling permanente.

La API está en desarrollo: se prioriza la arquitectura del motor sobre la compatibilidad binaria o de código fuente con consumidores antiguos. Recompilar los consumidores.

## Estructura

| Ruta | Contenido |
|---|---|
| `include/` | Cabeceras públicas con los nuevos nombres; `detail/` contiene auxiliares de implementación, no API estable. |
| `src/core/` | GlyphCanvas, primitivas y tema común. |
| `src/controls/` | Entradas, botones, selectores, menús, barras, widgets y tablas. |
| `src/graphics/` | Gráficos e históricos térmicos. |
| `src/desktop/` | Ventanas, diálogos, color, fuentes, bandeja, notificaciones y utilidades. |
| `src/adapters/predator/` | Iconos y widgets específicos de PredatorNative. |
| `src/adapters/list/` | Iconos y widgets de lista procedentes de WUHideNative. |
| `resources/` | Recurso RC opcional del selector de color. |
| `cmake/` | Módulos, selección de iconos, manifiesto de fuentes y targets de desarrollo. |
| `examples/catalogs/` y `examples/demos/` | Páginas reutilizadas por LedoGDIStudio. |
| `tests/portable/`, `tests/win32/`, `tests/cmake/` | Pruebas separadas por plataforma. |
| `examples/studio/` | Studio y benchmark opcionales, fuera de la biblioteca. |
| `tools/` | Scripts PowerShell de auditoría y comparación. |
| `docs/` y `docs/history/` | Auditoría actual y documentación histórica. |
| `.github/workflows/` | CI Windows y portable. |

## Compilación Windows x64

Desde la raíz, con Visual Studio 2022 y SDK de Windows:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DLEDO_GDI_TESTS=ON -DLEDO_GDI_BUILD_STUDIO=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
```

LedoGDIStudio.exe reúne los catálogos, demostraciones y benchmark en un solo ejecutable interactivo. Las pruebas automáticas conservan sus ejecutables independientes; los consumidores no los enlazan. El target de biblioteca es LedoGDIEngine; las opciones usan LEDO_GDI_. Studio está desactivado por defecto e independiente de las pruebas. La biblioteca conserva el runtime estático, optimizaciones de enlace en Release y soporte opcional LTO.

## Integración selectiva

Ejemplo de consumidor CMake (ajustar la ruta local):

```cmake
set(LEDO_GDI_MODULES "grid;widgets;input" CACHE STRING "" FORCE)
add_subdirectory(LedoGDIEngine)
target_link_libraries(MiAplicacion PRIVATE LedoGDIEngine)
```

El núcleo está siempre disponible. `grid` arrastra `scrollbar` e `input` automáticamente. `controls` incorpora `tooltip` a su cierre de dependencias para la barra de herramientas. Para enlazar únicamente lo necesario, configurar `LEDO_GDI_MODULES` (`ALL`, `NONE` o lista) y los catálogos `LEDO_GDI_BASIC_GLYPHS`, `LEDO_GDI_PREDATOR_GLYPHS`, `LEDO_GDI_LIST_GLYPHS`, `LEDO_GDI_ACTION_GLYPHS`. El manifiesto de dependencias es `cmake/LedoGDIModules.cmake`. El selector de color requiere el módulo `color_picker` y `ledo_gdi_enable_color_picker(MiAplicacion)`.

## Pruebas portables

```sh
cmake -S . -B build-portable -DLEDO_GDI_PORTABLE_TESTS_ONLY=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-portable
ctest --test-dir build-portable --output-on-failure
```

Las pruebas portables verifican modelos y manifiestos; no sustituyen la compilación y ejecución Win32.

## Documentación

- [Auditoría y limpieza actual](docs/AUDITORIA_v0.8.14.md).
- [Historial de versiones](docs/history/INDEX.md). Las notas históricas pueden describir APIs sustituidas.

## Compilar únicamente el motor

```powershell
cmake -S . -B build-engine -G "Visual Studio 17 2022" -A x64
cmake --build build-engine --config Release --target LedoGDIEngine
```

Para Studio sin pruebas, añadir `-DLEDO_GDI_BUILD_STUDIO=ON`. El icono se incorpora como recurso de Studio, no como dependencia de la biblioteca.

## Studio portable (un único EXE)

`powershell -ExecutionPolicy Bypass -File tools/build-studio-portable.ps1`

Compila solamente el target Studio y su biblioteca estática interna, con /MT en Release y los recursos incorporados. La salida para distribuir es `dist/LedoGDIStudio.exe`. No requiere instalador ni DLL propias; utiliza las DLL del sistema Windows 10/11 x64. La biblioteca `.lib` es un intermedio de compilación, no un archivo necesario para ejecutar Studio. Las pruebas CTest se conservan en la compilación de validación separada. GitHub Actions publica únicamente el EXE de Studio una vez superada la validación Windows.

- [Corrección de compilación v0.8.15](docs/FIX_v0.8.15.md).

- [Corrección de arrastre v0.8.16](docs/FIX_v0.8.16.md).

- [Suavizado y encabezado v0.8.17](docs/GRAPHICS_v0.8.17.md).

- [Corrección de encabezado e iconos técnicos v0.8.18](docs/FIX_v0.8.18.md).

- [Panel anclado, carga y esquinas v0.8.19](docs/UI_v0.8.19.md).

- [Composición de esquinas v0.8.20](docs/ESQUINAS_v0.8.20.md).

- [Paleta rectangular, foco reforzado y título regular v0.8.21](docs/UI_v0.8.21.md).
