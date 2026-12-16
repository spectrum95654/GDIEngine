# v0.8.15 — Corrección de compilación MSVC

- Widgets: inclusión directa de LedoGDIGridModel.hpp, que declara split_extent. No se duplica el algoritmo.
- ColorPicker: nombres locales panel_width y panel_height en dock_panel, sin ocultar las constantes del espacio de nombres.
- Actualización de versión de Studio, recursos y CMake.
- No se eliminan archivos. La compilación MSVC y la ejecución Win32 deben verificarse en Windows.
