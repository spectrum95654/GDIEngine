#pragma once
#include "GDIInput.hpp"
#include "GDITagModel.hpp"
#include "GDIControls.hpp"
#include "GDIAction.hpp"
namespace gdi_engine {
// Optional compound controls: owned by parent HWND, no workers or timers.
inline constexpr unsigned GDI_ENGINE_TAGS_CHANGED=0x7104;
HWND create_tag_input(HWND parent,int id) noexcept;
bool tag_input_add(HWND,const wchar_t*) noexcept;
bool tag_input_remove(HWND,std::size_t) noexcept;
bool tag_input_values(HWND,std::vector<std::wstring>&) noexcept;
// An EDIT with an adjacent GDI eye button. Parent receives EN_CHANGE from field.
struct PasswordField {HWND edit=nullptr,button=nullptr;};
PasswordField create_password_field(HWND parent,int edit_id,int button_id,const wchar_t* text=L"") noexcept;
// Host calls on the eye button's BN_CLICKED; field remains an ordinary EDIT.
bool toggle_password_field(PasswordField) noexcept;
void place_password_field(PasswordField,RECT) noexcept;
struct CommandEntry {unsigned id;const wchar_t* text;};
// Synchronous searchable popup. Return 0 on cancel. No hooks or registration.
unsigned show_command_palette(HWND anchor,const CommandEntry*,int count) noexcept;
}
