# Experimental developer executable, never linked into the library or Studio.
add_executable(gdi_engine_transfer EXCLUDE_FROM_ALL main.cpp)
target_link_libraries(gdi_engine_transfer PRIVATE GDIEngine psapi)
target_compile_options(gdi_engine_transfer PRIVATE /W4 /utf-8 /EHsc /Gy /Gw $<$<CONFIG:Release>:/O2>)
if(GDI_ENGINE_LTO)
  target_compile_options(gdi_engine_transfer PRIVATE $<$<CONFIG:Release>:/GL>)
endif()
set_property(TARGET gdi_engine_transfer PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
