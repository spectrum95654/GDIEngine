#pragma once
#include <windows.h>
#include <optional>
#include "LedoGDIColorModel.hpp"
namespace ledo_gdi {
// Modal, allocation only while open. resource_module must contain LedoGDIColorPicker.rc.
std::optional<color_model::LedColor> choose_color(HWND owner,color_model::LedColor initial,HINSTANCE resource_module=nullptr);
}
