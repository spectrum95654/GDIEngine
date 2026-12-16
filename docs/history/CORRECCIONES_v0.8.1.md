# LedoGDIEngine v0.8.1 — corrección de compilación

Base: v0.8.0. Registro de GitHub Actions 49663518121 (15/12/2026): la biblioteca LedoGDIEngine.lib y los ejecutables de prueba se generaron con MSVC x64 Release. Studio falló con C2512 en tres instancias de OwnedPage<State>. CTest no se ejecutó debido al error de compilación.

## Correcciones
- GdiOwner separa el constructor por defecto (no explícito, handle nulo) del constructor explícito que adopta un handle. Permite inicializar agregados con `{}` y conserva RAII y la prohibición de conversiones implícitas desde handles.
- CB_GETLBTEXT copia la longitud conocida incluyendo el terminador, sin wcscpy. Como en el ComboBox Win32, el llamador debe reservar CB_GETLBTEXTLEN + 1 caracteres; el mensaje no comunica la capacidad del búfer.
- MSVC: las pruebas incluyen forzosamente tests/assertions_enabled.hpp, que elimina NDEBUG antes de las cabeceras, en vez de pasar /UNDEBUG junto con /DNDEBUG. No se altera la configuración de producción. GCC conserva -UNDEBUG.
- Regresiones Win32: inicialización agregada y movimiento de GdiOwner, copia de texto y comprobación de terminador, centinela e índice inválido.
- Versión 0.8.1 en CMake, README, títulos y metadatos de Studio.

## Validación
- GCC Release portable: 21/21.
- GCC Debug + UBSan portable: 21/21.
- Pendiente: recompilar con MSVC, ejecutar CTest Release y Debug, smoke de Studio y auditorías selectivas. No se ha ejecutado código gráfico Win32 en este entorno.
- No se eliminan ni reubican archivos. No se añaden módulos, iconos, dependencias, servicios ni temporizadores.
