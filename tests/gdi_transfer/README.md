# GDIEngine v0.8.32 — benchmark de referencia de transferencias GDI

Este complemento de desarrollo compara `StretchDIBits`, `SetDIBitsToDevice` y `BitBlt` con una `DibSurface` (DIBSection de 32 bits top-down). Desde v0.8.32, producción usa exclusivamente BitBlt para GlyphCanvas. Los otros dos métodos existen aquí solo como referencias experimentales, no como respaldo del motor. No se vincula a Studio ni a las aplicaciones. Windows x64, C++17, MSVC, CRT estático; no requiere administrador.

## Ejecutar desde GitHub Actions

1. Usar el repositorio de v0.8.32. Ejecutar manualmente **GDIEngine audit x64** (no el workflow rápido).
2. Descargar el artefacto `benchmark-x64`, extraerlo en una carpeta local. Contiene `gdi_engine_transfer.exe`, `run-transfer.cmd`, los CSV del runner y este README. El workflow existente de build rápido y su artefacto de Studio no cambian.
3. Ejecutar `run-transfer.cmd` en el equipo real con Windows. Para una prueba de funcionamiento inicial se puede ejecutar `run-transfer.cmd --quick` desde una consola. Cada ejecución crea un nombre CSV distinto en la carpeta del ejecutable. Enviar el CSV local completo; el código de salida debe ser 0.

Alternativa desde una consola con MSVC y CMake:

```powershell
cmake -S . -B build-transfer -G "Visual Studio 17 2022" -A x64 -DGDI_ENGINE_TRANSFER_BENCHMARK=ON
cmake --build build-transfer --config Release --target gdi_engine_transfer --parallel 2
& .\build-transfer\tests\gdi_transfer\Release\gdi_engine_transfer.exe gdi-transfer-local-smoke.csv --quick
if ($LASTEXITCODE -ne 0) { throw 'Smoke failed' }
& .\build-transfer\tests\gdi_transfer\Release\gdi_engine_transfer.exe gdi-transfer-local.csv
if ($LASTEXITCODE -ne 0) { throw 'Benchmark failed' }
```

## Protocolo

- Seis máscaras reales de GlyphCanvas: System, Memory, Search, Usb, Bluetooth, HistoryChart. Se recuperan los 17 niveles de cobertura de sus píxeles grises. Tres pares de colores: claro, acento y oscuro. El origen BGRX y el resultado RGB se verifican independientemente mediante la tabla escalar.
- 35 combinaciones: 12/16/20/24/32/40/48 px lógicos; 96/120/144/192/288 DPI (tamaño físico mediante MulDiv). No es necesario cambiar el escalado de Windows.
- `dynamic_sse2`: en cada operación se recompone una de las seis máscaras y se rota el estilo; se usa el mismo compositor SSE2 original para todas las rutas. BitBlt escribe directamente en una DIBSection reutilizada, sin copiar desde un segundo vector, e incluye `GdiFlush` antes de volver a escribirla.
- `static_transfer`: los mismos píxeles de un icono ya compuesto se transfieren repetidamente, sin modificar el origen. BitBlt puede utilizar el batching normal. Todas las modalidades incluyen el flush final dentro del intervalo medido.
- Mismo destino DIBSection de 32 bits, con margen y posición no nula. Las tres rutas se calientan antes de medir. Los tres métodos se prueban en cada orden durante las tres rondas de cada escenario/configuración. Se alterna el orden de escenarios y se rota la permutación entre configuraciones.
- Antes de cronometrar se validan todos los iconos y estilos, con y sin recorte; se comprueban bordes de centinela y RGB visible, ignorando el byte reservado X. Tras cada medición se verifica el último dibujo, recursos GDI/USER y liberación del origen. Cualquier discrepancia produce salida no cero y un CSV incompleto que no debe utilizarse para decidir.
- Full: 100 000 dibujos por fila, 3 rondas, 630 filas, 63 millones de operaciones medidas. Quick: 1 000 por fila, 1 ronda, 210 filas, 210 000 operaciones medidas. Quick valida funcionamiento, no decide rendimiento.

## Interpretación

Comparar filas emparejadas por escenario, DPI, tamaño y ronda. Usar medianas por configuración y considerar especialmente 96 DPI (100 %) y tamaños utilizados en las aplicaciones. La prioridad es `dynamic_sse2`; `static_transfer` indica el potencial cuando el origen es inmutable, pero no justifica por sí solo almacenar iconos coloreados.

El CSV registra tiempos de pared, CPU de proceso, ciclos del hilo (no convertir a tiempo sin conocer frecuencia), coste de preparación de origen, bytes de píxeles, working set, memoria privada, objetos GDI/USER antes, activos, después y liberados, límite de batching y validación RGB. CPU por fila puede tener resolución gruesa; los ciclos y el tiempo de pared complementan ese dato. El consumo de proceso incluye efectos de asignador y sistema; no atribuir todas sus diferencias al búfer. BitBlt tiene un DC y un bitmap adicionales mientras su superficie está activa. No se mantiene ninguna de las rutas competidoras asignada durante la medida de otra. Los bytes del origen contabilizan exclusivamente píxeles y no el overhead GDI.

El banco aísla transferencia y composición caliente, no toda la llamada `draw` (búsqueda de caché, generación de tabla y máscaras quedan fuera; la cabecera BITMAPINFO se prepara una vez para todas las rutas). El destino es una superficie de memoria, no la pantalla, y los DPI representan dimensiones físicas simuladas; no pretende medir GPU, compositor de escritorio ni todo el motor. El mejor candidato tendrá que verificarse después en la ruta real y en las pruebas Win32 antes de sustituir la producción. No hay resultados Windows de este complemento todavía.

Para elegir: exigir equivalencia y ausencia de fugas; verificar ahorro de CPU/ciclos reproducible en las rondas dinámicas; revisar memoria y objetos retenidos; en caso de empate preferir la ruta más simple sin recursos persistentes. No cambiar automáticamente la implementación por el resultado de la prueba estática.
