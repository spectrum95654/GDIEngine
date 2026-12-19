# Explicit source manifest: one entry per production translation unit.
set(GDI_ENGINE_CORE_SOURCES
  src/core/GDIEngine.cpp
  src/core/GDIUI.cpp
  src/core/GDIColorPalette.cpp
  src/core/GDITheme.cpp
)
set(GDI_ENGINE_ANIMATION_SOURCES src/core/GDIAnimation.cpp)
set(GDI_ENGINE_SOURCE_controls src/controls/GDIControls.cpp src/controls/GDIExtraControls.cpp)
set(GDI_ENGINE_SOURCE_chart src/graphics/GDIChart.cpp src/graphics/GDIAdvancedCharts.cpp)
set(GDI_ENGINE_SOURCE_predator_icons src/adapters/predator/GDIPredator.cpp)
set(GDI_ENGINE_SOURCE_predator_widgets src/adapters/predator/GDIPredatorWidgets.cpp)
set(GDI_ENGINE_SOURCE_color_picker src/desktop/GDIColorPicker.cpp)
set(GDI_ENGINE_SOURCE_curve src/graphics/GDICurve.cpp)
set(GDI_ENGINE_SOURCE_list_icons src/adapters/list/GDIList.cpp)
set(GDI_ENGINE_SOURCE_list_widgets src/adapters/list/GDIListWidgets.cpp)
set(GDI_ENGINE_SOURCE_fonts src/desktop/GDIFonts.cpp)
set(GDI_ENGINE_SOURCE_options src/desktop/GDIOptions.cpp)
set(GDI_ENGINE_SOURCE_panel src/desktop/GDIPanel.cpp)
set(GDI_ENGINE_SOURCE_toast src/desktop/GDIToast.cpp)
set(GDI_ENGINE_SOURCE_tray src/desktop/GDITray.cpp)
set(GDI_ENGINE_SOURCE_window src/desktop/GDIWindow.cpp)
set(GDI_ENGINE_SOURCE_scrollbar src/controls/GDIScrollBar.cpp)
set(GDI_ENGINE_SOURCE_dropdown src/controls/GDIDropdown.cpp)
set(GDI_ENGINE_SOURCE_dialog src/desktop/GDIDialog.cpp)
set(GDI_ENGINE_SOURCE_action_buttons src/controls/GDIAction.cpp src/controls/GDILoading.cpp)
set(GDI_ENGINE_SOURCE_popup src/controls/GDIPopup.cpp)
set(GDI_ENGINE_SOURCE_tooltip src/controls/GDITooltip.cpp)
set(GDI_ENGINE_SOURCE_input src/controls/GDIInput.cpp src/controls/GDIAdvancedInput.cpp)
set(GDI_ENGINE_SOURCE_widgets src/controls/GDIWidgets.cpp src/controls/GDIInfoWidgets.cpp src/controls/GDIVisualWidgets.cpp)
set(GDI_ENGINE_SOURCE_grid src/controls/GDIGrid.cpp src/controls/GDILogView.cpp)
set(GDI_ENGINE_SOURCE_diagnostics src/core/GDIDiagnostics.cpp)
set(GDI_ENGINE_SOURCE_accessibility src/controls/GDIAccessibility.cpp)
set(GDI_ENGINE_SOURCE_composite src/controls/GDIComposite.cpp)
