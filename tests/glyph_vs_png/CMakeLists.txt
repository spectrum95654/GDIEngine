# Explicitly enabled by the audit or a developer; never a dependency of GDIEngine/GDIStudio.
add_executable(gdi_engine_glyph_vs_png EXCLUDE_FROM_ALL main.cpp)
target_link_libraries(gdi_engine_glyph_vs_png PRIVATE GDIEngine windowscodecs ole32 psapi)
target_compile_options(gdi_engine_glyph_vs_png PRIVATE /W4 /utf-8 /EHsc /Gy /Gw $<$<CONFIG:Release>:/O2>)
set_property(TARGET gdi_engine_glyph_vs_png PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
