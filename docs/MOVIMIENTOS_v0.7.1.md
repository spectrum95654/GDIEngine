> Documento histórico: identificadores actualizados a la nomenclatura v0.8.0; los resultados y fechas corresponden a su versión original.

# LedoGDIEngine v0.7.1 — manifiesto de reubicación

Base: v0.7.0. Se reubican 68 archivos. Todas las rutas antiguas de esta tabla deben desaparecer del árbol al aplicar el ZIP diferencial. No se ha eliminado definitivamente ningún archivo fuente ni prueba. Algunos archivos reubicados además reciben cambios.

**Recomendación:** utilizar el ZIP completo en un directorio limpio o sustituir el árbol versionado de v0.7.0 (preservar `.git` y archivos personales). Si se aplica el ZIP diferencial, retirar primero exactamente las rutas de la columna anterior, y luego extraer el ZIP manteniendo sus rutas. No borrar las carpetas completas si contienen archivos propios.

| Ruta antigua (retirar) | Ruta nueva |
|---|---|
| `docs/VALIDACION_v0.6.0.md` | `docs/history/VALIDACION_v0.6.0.md` |
| `docs/VALIDACION_v0.6.1.md` | `docs/history/VALIDACION_v0.6.1.md` |
| `docs/VALIDACION_v0.7.0.md` | `docs/history/VALIDACION_v0.7.0.md` |
| `examples/catalog.cpp` | `examples/catalogs/catalog.cpp` |
| `examples/control_catalog.cpp` | `examples/catalogs/control_catalog.cpp` |
| `examples/demo.cpp` | `examples/demos/demo.cpp` |
| `examples/scrollbar_demo.cpp` | `examples/demos/scrollbar_demo.cpp` |
| `examples/window_demo.cpp` | `examples/demos/window_demo.cpp` |
| `src/LedoGDIAction.cpp` | `src/controls/LedoGDIAction.cpp` |
| `src/LedoGDIChart.cpp` | `src/graphics/LedoGDIChart.cpp` |
| `src/LedoGDIColorPicker.cpp` | `src/desktop/LedoGDIColorPicker.cpp` |
| `src/LedoGDIControls.cpp` | `src/controls/LedoGDIControls.cpp` |
| `src/LedoGDICurve.cpp` | `src/graphics/LedoGDICurve.cpp` |
| `src/LedoGDIDialog.cpp` | `src/desktop/LedoGDIDialog.cpp` |
| `src/LedoGDIDropdown.cpp` | `src/controls/LedoGDIDropdown.cpp` |
| `src/LedoGDIFonts.cpp` | `src/desktop/LedoGDIFonts.cpp` |
| `src/LedoGDIGrid.cpp` | `src/controls/LedoGDIGrid.cpp` |
| `src/LedoGDIEngine.cpp` | `src/core/LedoGDIEngine.cpp` |
| `src/LedoGDIInput.cpp` | `src/controls/LedoGDIInput.cpp` |
| `src/LedoGDIList.cpp` | `src/adapters/list/LedoGDIList.cpp` |
| `src/LedoGDIListWidgets.cpp` | `src/adapters/list/LedoGDIListWidgets.cpp` |
| `src/LedoGDIOptions.cpp` | `src/desktop/LedoGDIOptions.cpp` |
| `src/LedoGDIPanel.cpp` | `src/desktop/LedoGDIPanel.cpp` |
| `src/LedoGDIPopup.cpp` | `src/controls/LedoGDIPopup.cpp` |
| `src/LedoGDIPredator.cpp` | `src/adapters/predator/LedoGDIPredator.cpp` |
| `src/LedoGDIPredatorWidgets.cpp` | `src/adapters/predator/LedoGDIPredatorWidgets.cpp` |
| `src/LedoGDIScrollBar.cpp` | `src/controls/LedoGDIScrollBar.cpp` |
| `src/LedoGDITheme.cpp` | `src/core/LedoGDITheme.cpp` |
| `src/LedoGDIToast.cpp` | `src/desktop/LedoGDIToast.cpp` |
| `src/LedoGDITooltip.cpp` | `src/controls/LedoGDITooltip.cpp` |
| `src/LedoGDITray.cpp` | `src/desktop/LedoGDITray.cpp` |
| `src/LedoGDIUI.cpp` | `src/core/LedoGDIUI.cpp` |
| `src/LedoGDIWidgets.cpp` | `src/controls/LedoGDIWidgets.cpp` |
| `src/LedoGDIWindow.cpp` | `src/desktop/LedoGDIWindow.cpp` |
| `tests/action_gdi_tests.cpp` | `tests/win32/action_gdi_tests.cpp` |
| `tests/action_model_tests.cpp` | `tests/portable/action_model_tests.cpp` |
| `tests/advanced_model_tests.cpp` | `tests/portable/advanced_model_tests.cpp` |
| `tests/benchmark.cpp` | `tests/benchmarks/benchmark.cpp` |
| `tests/catalog_tests.cpp` | `tests/win32/catalog_tests.cpp` |
| `tests/color_tests.cpp` | `tests/portable/color_tests.cpp` |
| `tests/controls_tests.cpp` | `tests/win32/controls_tests.cpp` |
| `tests/curve_tests.cpp` | `tests/portable/curve_tests.cpp` |
| `tests/desktop_tests.cpp` | `tests/win32/desktop_tests.cpp` |
| `tests/dialog_layout_tests.cpp` | `tests/portable/dialog_layout_tests.cpp` |
| `tests/dropdown_model_tests.cpp` | `tests/portable/dropdown_model_tests.cpp` |
| `tests/dropdown_tests.cpp` | `tests/win32/dropdown_tests.cpp` |
| `tests/gdi_tests.cpp` | `tests/win32/gdi_tests.cpp` |
| `tests/grid_model_tests.cpp` | `tests/portable/grid_model_tests.cpp` |
| `tests/grid_tests.cpp` | `tests/win32/grid_tests.cpp` |
| `tests/history_tests.cpp` | `tests/portable/history_tests.cpp` |
| `tests/input_tests.cpp` | `tests/win32/input_tests.cpp` |
| `tests/interaction_model_tests.cpp` | `tests/portable/interaction_model_tests.cpp` |
| `tests/layout_tests.cpp` | `tests/portable/layout_tests.cpp` |
| `tests/list_gdi_tests.cpp` | `tests/win32/list_gdi_tests.cpp` |
| `tests/list_tests.cpp` | `tests/portable/list_tests.cpp` |
| `tests/module_graph_tests.cmake` | `tests/cmake/module_graph_tests.cmake` |
| `tests/numeric_model_tests.cpp` | `tests/portable/numeric_model_tests.cpp` |
| `tests/osd_position_tests.cpp` | `tests/portable/osd_position_tests.cpp` |
| `tests/popup_tests.cpp` | `tests/win32/popup_tests.cpp` |
| `tests/scroll_model_tests.cpp` | `tests/portable/scroll_model_tests.cpp` |
| `tests/scrollbar_tests.cpp` | `tests/win32/scrollbar_tests.cpp` |
| `tests/selection_tests.cmake` | `tests/cmake/selection_tests.cmake` |
| `tests/selective_smoke.cpp` | `tests/win32/selective_smoke.cpp` |
| `tests/theme_tests.cpp` | `tests/win32/theme_tests.cpp` |
| `tests/tooltip_tests.cpp` | `tests/win32/tooltip_tests.cpp` |
| `tests/widgets_tests.cpp` | `tests/win32/widgets_tests.cpp` |
| `tests/window_layout_tests.cpp` | `tests/portable/window_layout_tests.cpp` |
| `tests/window_tests.cpp` | `tests/win32/window_tests.cpp` |
