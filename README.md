# LedoGDIEngine v0.8.8 — motor gráfico nativo

**By Abel Elias Ledo Amachi** · C++17 · Windows x64 (MSVC) · Win32/GDI + GlyphCanvas · biblioteca estática.

Motor gráfico modular para aplicaciones nativas de configuración y administración de hardware. Mantiene los 23 módulos opcionales y la selección de iconos de v0.7.0. No incorpora exportación PNG, WIC, GDI+, Direct2D, DirectWrite, .NET, Electron ni WebView2. No añade servicios, procesos residentes ni polling permanente.

Esta versión amplía tarjetas, pestañas, curvas, matrices y el catálogo de iconos, conservando la tarjeta de perfil activo de v0.7.4. No pretende certificar Windows sin ejecutar sus pruebas. La identidad, cabeceras, namespace y símbolos propios se han renombrado sin alias de compatibilidad. Recompilar consumidores con la biblioteca nueva; no reutilizar objetos de versiones anteriores.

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
| `tests/portable/`, `tests/win32/`, `tests/cmake/`, `tests/benchmarks/` | Pruebas separadas por plataforma y herramientas de medición. |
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

El núcleo está siempre disponible. `grid` arrastra `scrollbar` automáticamente. `controls` incorpora `tooltip` a su cierre de dependencias para la barra de herramientas. Para enlazar únicamente lo necesario, configurar `LEDO_GDI_MODULES` (`ALL`, `NONE` o lista) y los catálogos `LEDO_GDI_BASIC_GLYPHS`, `LEDO_GDI_PREDATOR_GLYPHS`, `LEDO_GDI_LIST_GLYPHS`, `LEDO_GDI_ACTION_GLYPHS`. El manifiesto de dependencias es `cmake/LedoGDIModules.cmake`. El selector de color requiere el módulo `color_picker` y `ledo_gdi_enable_color_picker(MiAplicacion)`.

Los archivos de implementación cambiaron de ruta. Si el consumidor enumera CPP directamente en vez de enlazar el target CMake, actualizar su lista según [movimientos de archivos](docs/MOVIMIENTOS_v0.7.1.md). Las rutas de `#include` públicas han cambiado de nombre. No mezclar archivos antiguos con la estructura nueva.

## Pruebas portables

```sh
cmake -S . -B build-portable -DLEDO_GDI_PORTABLE_TESTS_ONLY=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-portable
ctest --test-dir build-portable --output-on-failure
```

La validación y el cambio de identidad de esta versión se detallan en docs/IDENTIDAD_v0.8.0.md. La suite portable no compila código Win32. La v0.8.1 compiló con MSVC x64 Release y superó 38/39 pruebas, incluida Studio. La v0.8.2 refuerza la prueba de recursos de listas; véase docs/CORRECCIONES_v0.8.2.md.

## Documentación

- [Auditoría de v0.7.1](docs/AUDITORIA_v0.7.1.md).
- [API y alcance de controles v0.7.0](docs/history/VALIDACION_v0.7.0.md) (referencia funcional anterior, conserva sus limitaciones).
- [Historial y ejemplos anteriores](docs/history/README_hasta_v0.7.0.md). Los apartados históricos pueden describir APIs o comportamientos reemplazados.
- [Rutas reubicadas y actualización del ZIP diferencial](docs/MOVIMIENTOS_v0.7.1.md).

- [Indicadores de progreso v0.7.2](docs/PROGRESO_v0.7.2.md).

- [Nuevos controles v0.7.3: API y validación](docs/CONTROLES_v0.7.3.md).

- [Tarjeta de perfil activo v0.7.4: API, diseño original y validación](docs/TARJETA_ACTIVA_v0.7.4.md).

- [Componentes e iconos v0.7.5](docs/COMPONENTES_v0.7.5.md).

- [Catálogo unificado v0.7.6](docs/STUDIO_v0.7.6.md).

## Compilar únicamente el motor

```powershell
cmake -S . -B build-engine -G "Visual Studio 17 2022" -A x64
cmake --build build-engine --config Release --target LedoGDIEngine
```

Para Studio sin pruebas, añadir `-DLEDO_GDI_BUILD_STUDIO=ON`. El icono se incorpora como recurso de Studio, no como dependencia de la biblioteca.

## Studio portable (un único EXE)

`powershell -ExecutionPolicy Bypass -File tools/build-studio-portable.ps1`

Compila solamente el target Studio y su biblioteca estática interna, con /MT en Release y los recursos incorporados. La salida para distribuir es `dist/LedoGDIStudio.exe`. No requiere instalador ni DLL propias; utiliza las DLL del sistema Windows 10/11 x64. La biblioteca `.lib` es un intermedio de compilación, no un archivo necesario para ejecutar Studio. Las pruebas CTest se conservan en la compilación de validación separada. GitHub Actions publica únicamente el EXE de Studio una vez superada la validación Windows.

Studio v0.8.3 amplía el catálogo a 13 páginas y utiliza el encabezado común. Consulte `docs/COBERTURA_STUDIO_v0.8.3.md` para el inventario y las limitaciones.

La v0.8.4 corrige la llamada a `sparkline` en Studio sin modificar la API ni el motor de producción. Véase docs/CORRECCIONES_v0.8.4.md.

La v0.8.5 incorpora una primera fase de consolidación (botones, matriz, curvas, RGB y listas de Studio). Véase `docs/CONSOLIDACION_v0.8.5.md` para el alcance real y pendientes.

La v0.8.6 corrige la auditoría de Studio; véase `docs/CORRECCION_STUDIO_v0.8.6.md`.

### v0.8.7

Consolidación visual: encabezado de 32 px, sliders suavizados, progreso configurable, cuadrícula moderna, tarjetas de parámetros y notificaciones GDI. Véase [alcance y pendientes](docs/CONSOLIDACION_v0.8.7.md). La compilación y validación visual Win32 de esta revisión aún están pendientes.

### v0.8.8

Revisión iconográfica y catálogo compacto en español con comparación de tamaños. Véase [auditoría](docs/ICONOGRAFIA_v0.8.8.md).
