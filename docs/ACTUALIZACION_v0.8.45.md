# GDIEngine v0.8.45 — actualización de código fuente

Base: `GDIEngine_v0.8.44_source.zip` (archivo proporcionado por el usuario).

SHA-256 de la base: `d8b8580598fcb52e2206b59a04f67fb037b7ea8a99331b67a3fe70191c308aa1`.

## Cambios implementados

- Slider horizontal: manejo común de rueda vertical/horizontal y teclado, acumulación independiente de deltas de precisión por eje, pasos de línea/página configurables, límites saturados y notificaciones únicamente cuando cambia el valor. Se conserva el arrastre en vivo y la API nativa del Trackbar. No se añaden temporizadores ni asignaciones de memoria por slider.
- Popup: región redondeada ajustada para incluir los últimos píxeles derecho/inferior y limitada a las dimensiones del cliente. Se conserva el marco compartido; FloatingNotice reutiliza la región y el borde de los menús/desplegables. Radio lógico 8 px, borde 1 px y padding 4 px.
- Panel flotante interactivo `show_popup_panel`: contenedor Win32 de vida limitada, posicionamiento dentro del monitor, controles hijos, callbacks de creación/pintura/mensajes/destrucción y cierre por Escape/fuera de foco. Se incluye manejo de menús y ComboBox hijos. El consumidor debe proporcionar contenido, scroll y suscripciones; no se incluyen funciones específicas de audio ni de dispositivos.
- Se conserva la modularidad, el enlace estático, la configuración SSE2, la tipografía y las métricas existentes. Los workflows siguen separados. La prueba Win32 `popup` se añade al conjunto rápido.
- Versionado CMake, recursos, Studio y documentación actualizado.

## Pruebas ejecutadas en este entorno

Configuración y compilación Release con CMake + Ninja + GNU C++ 14.2, opción `GDI_ENGINE_PORTABLE_TESTS_ONLY=ON`.

Resultado: **28/28 pruebas portátiles aprobadas** (incluidas las comprobaciones nuevas de acumulación, saturación y posición de panel). No se ha ejecutado el código Win32 ni compilado con MSVC. No se entregan binarios. Los casos Win32 agregados para sliders, bordes, panel y menús anidados deberán verificarse en Windows x64. Tampoco se ha medido consumo de recursos o parpadeo real en pantalla.

## Validación en Windows

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DGDI_ENGINE_TESTS=ON -DGDI_ENGINE_BUILD_STUDIO=ON
cmake --build build --config Release --parallel 2
ctest --test-dir build -C Release --output-on-failure
```

Comprobar manualmente en Studio: rueda, touchpad, teclado y arrastre de sliders, temas claro/oscuro, cuatro bordes de menús y desplegables, pérdida de foco y redimensionamiento. La integración de PredatorNative v0.6.0 y sus funcionalidades específicas no forma parte de este paquete. Los acuerdos de interfaz de PredatorNative se conservan pendientes de implementar.

## Archivos modificados respecto a v0.8.44 (19)

- `CMakeLists.txt`
- `README.md`
- `cmake/GDIDevelopment.cmake`
- `examples/demos/window_demo.cpp`
- `examples/studio/main.cpp`
- `include/GDIControls.hpp`
- `include/GDIDropdownModel.hpp`
- `include/GDIInteractionModel.hpp`
- `include/GDIPopup.hpp`
- `include/detail/GDIPopupFrame.hpp`
- `resources/GDIStudio.rc`
- `src/controls/GDIControls.cpp`
- `src/controls/GDIPopup.cpp`
- `src/desktop/GDIToast.cpp`
- `tests/portable/dropdown_model_tests.cpp`
- `tests/portable/interaction_model_tests.cpp`
- `tests/win32/controls_tests.cpp`
- `tests/win32/dropdown_tests.cpp`
- `tests/win32/popup_tests.cpp`

## Archivos nuevos

- `docs/ACTUALIZACION_v0.8.45.md`

## Archivos eliminados

Ninguno.
