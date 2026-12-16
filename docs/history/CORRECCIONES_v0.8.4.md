# Correcciones v0.8.4

El registro MSVC x64 Release del 15/12/2026 confirma que la biblioteca estática se compiló, pero Studio falló con C2660 en `examples/studio/components.cpp`, línea 46. La función `sparkline` tiene seis parámetros; se elimina el tema temporal y el séptimo argumento de la llamada. El parámetro de fondo del callback permanece en su firma y no se usa: el pintor no rellena el fondo. No cambia la API pública, ni el código de producción, ni la configuración del portable.

Se actualizan versión de CMake, títulos de Studio, metadatos RC y README a 0.8.4. Las 13 páginas se conservan.

Validación: 21/21 pruebas portables GCC Release y 21/21 Debug con UBSan. No compilan las fuentes Win32; MSVC, CTest Windows y el artefacto portable quedan pendientes de una nueva ejecución de CI. No se cambia la prueba de recursos GDI de listas ni se relajan aserciones. El registro de v0.8.3 no llegó a CTest.
