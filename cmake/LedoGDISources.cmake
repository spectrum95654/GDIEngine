# Explicit source manifest: one entry per production translation unit.
set(LEDO_GDI_CORE_SOURCES
  src/core/LedoGDIEngine.cpp
  src/core/LedoGDIUI.cpp
  src/core/LedoGDIColorPalette.cpp
  src/core/LedoGDITheme.cpp
)
set(LEDO_GDI_ANIMATION_SOURCES src/core/LedoGDIAnimation.cpp)
set(LEDO_GDI_SOURCE_controls src/controls/LedoGDIControls.cpp src/controls/LedoGDIExtraControls.cpp)
set(LEDO_GDI_SOURCE_chart src/graphics/LedoGDIChart.cpp)
set(LEDO_GDI_SOURCE_predator_icons src/adapters/predator/LedoGDIPredator.cpp)
set(LEDO_GDI_SOURCE_predator_widgets src/adapters/predator/LedoGDIPredatorWidgets.cpp)
set(LEDO_GDI_SOURCE_color_picker src/desktop/LedoGDIColorPicker.cpp)
set(LEDO_GDI_SOURCE_curve src/graphics/LedoGDICurve.cpp)
set(LEDO_GDI_SOURCE_list_icons src/adapters/list/LedoGDIList.cpp)
set(LEDO_GDI_SOURCE_list_widgets src/adapters/list/LedoGDIListWidgets.cpp)
set(LEDO_GDI_SOURCE_fonts src/desktop/LedoGDIFonts.cpp)
set(LEDO_GDI_SOURCE_options src/desktop/LedoGDIOptions.cpp)
set(LEDO_GDI_SOURCE_panel src/desktop/LedoGDIPanel.cpp)
set(LEDO_GDI_SOURCE_toast src/desktop/LedoGDIToast.cpp)
set(LEDO_GDI_SOURCE_tray src/desktop/LedoGDITray.cpp)
set(LEDO_GDI_SOURCE_window src/desktop/LedoGDIWindow.cpp)
set(LEDO_GDI_SOURCE_scrollbar src/controls/LedoGDIScrollBar.cpp)
set(LEDO_GDI_SOURCE_dropdown src/controls/LedoGDIDropdown.cpp)
set(LEDO_GDI_SOURCE_dialog src/desktop/LedoGDIDialog.cpp)
set(LEDO_GDI_SOURCE_action_buttons src/controls/LedoGDIAction.cpp src/controls/LedoGDILoading.cpp)
set(LEDO_GDI_SOURCE_popup src/controls/LedoGDIPopup.cpp)
set(LEDO_GDI_SOURCE_tooltip src/controls/LedoGDITooltip.cpp)
set(LEDO_GDI_SOURCE_input src/controls/LedoGDIInput.cpp)
set(LEDO_GDI_SOURCE_widgets src/controls/LedoGDIWidgets.cpp src/controls/LedoGDIInfoWidgets.cpp)
set(LEDO_GDI_SOURCE_grid src/controls/LedoGDIGrid.cpp src/controls/LedoGDILogView.cpp)
