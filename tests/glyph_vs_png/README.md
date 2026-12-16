# Benchmark aislado: GlyphCanvas frente a PNG

Complemento de auditoría para **GDIEngine v0.8.32**. El benchmark no añade dependencias a la biblioteca; GDIStudio solo ofrece un lanzador opcional del proceso externo. WIC y COM se enlazan exclusivamente en `gdi_engine_glyph_vs_png.exe` (Windows x64, MSVC, runtime estático). No hay archivos PNG en los recursos de producción.

## Ejecutar

```powershell
cmake -S . -B build-png -G "Visual Studio 17 2022" -A x64 -DGDI_ENGINE_GLYPH_PNG_BENCHMARK=ON
cmake --build build-png --config Release --target gdi_engine_glyph_vs_png --parallel 2
& build-png/tests/glyph_vs_png/Release/gdi_engine_glyph_vs_png.exe glyph-vs-png.csv
```

Añadir `--quick` tras el nombre del CSV ejecuta una comprobación corta (16 y 48 px a 96 DPI). Añadir `--keep-png` conserva los archivos `.png` generados en una carpeta única junto al CSV; sin esa opción se eliminan al terminar (también ante errores normales). La carpeta usa el mismo volumen que el CSV, por lo que se puede elegir qué unidad medir. Ambas opciones pueden combinarse. El target está excluido de `ALL` incluso si se habilita la opción, y la compilación rápida de GitHub no la habilita. La auditoría manual o por etiqueta `v*` genera ambos CSV en el artefacto `audit-windows-reports`.

## Desde GDIStudio

Descarga `benchmark-x64` en la auditoría de GitHub y extrae todo en una carpeta. Abre GDIStudio → Rendimiento → Glyph vs. PNG (rápido o completo). El CSV se guarda automáticamente junto a los ejecutables, con fecha, hora, PID y sufijo único para evitar sobrescribir resultados. Extrae el paquete en una carpeta con permisos de escritura. No se utiliza un selector de archivos. Studio inicia el ejecutable vecino en una consola independiente, sin WIC ni COM en Studio para esta prueba; no espera ni consulta periódicamente el proceso. La consola informa el resultado; en Studio pulsa «Consultar resultado de la comparación» para verificar el código de salida y la ruta del CSV, incluso si cambiaste de página. Evita otras tareas durante la medición. La compilación rápida mantiene Studio solo, y el lanzador informa si falta el comparador. El artefacto de auditoría incluye ambos ejecutables y los CSV de GitHub.

## Metodología

- Seis iconos básicos del catálogo real: System, Memory, Search, Usb, Bluetooth y HistoryChart. Seis caben en las 32 entradas de `IconWorkspace`.
- 12, 16, 20, 24, 32, 40 y 48 px lógicos, a 96, 120, 144, 192 y 288 DPI; se informa el tamaño físico calculado con `MulDiv`. Cada combinación constituye un ensayo de resolución distinto.
- PNG lossless de 24 bits, generados en memoria antes de las mediciones a partir del resultado real de GlyphCanvas sobre fondo opaco. Se comprueban los 24 bits RGB, incluida la salida de las rutas de dibujo con caché. La codificación y la escritura inicial de los PNG se excluyen de los tiempos. La ruta de RAM usa los bytes comprimidos ya disponibles; la ruta de archivos usa exactamente esos mismos PNG guardados en disco y verifica su equivalencia RGB antes de medir. No se mide la creación de recursos PE.
- Ambas rutas dibujan en una DIB top-down de 32 bits del mismo tamaño. Desde v0.8.32, GlyphCanvas usa `BitBlt(SRCCOPY)` desde su DIBSection; PNG conserva `StretchDIBits(SRCCOPY)` para comparar con las mediciones anteriores. No se utiliza AlphaBlend. La prueba aislada de composición escalar/SSE2 conserva la transferencia StretchDIBits de referencia; no mide el backend nuevo. El contador `mask_composition_bytes` incluye ahora el payload de la DIB de composición, también para iconos pequeños. Las filas no representan una comparación universal entre vectores y PNG con el mismo backend.
- 2.000 operaciones de rasterización sin caché frente a decodificación WIC más dibujo. Cada iteración usa uno de los seis iconos. Las mediciones comienzan después de validar los fixtures, por lo que no representan la primera carga de DLL de un proceso nuevo.
- Primera población de las cachés: seis operaciones. Repintado repetido: 100.000 operaciones por ruta en las 35 combinaciones, hasta 144 px físicos. Se exige que quepan los seis iconos en el presupuesto y que `glyph_cache_warm_draw` tenga 100 % de aciertos. La v0.8.28 medía solo 2.000 operaciones en la fila `glyph_repeated_no_cache_over32`; comparar tiempo por operación y no totales.
- Cambio a color de acento y a fondo oscuro: se reutiliza la máscara de GlyphCanvas cuando es cacheable, frente a decodificar una variante PNG ya preparada. No se compara un algoritmo de recoloración PNG; tampoco se mide el coste de reescalar un PNG de menor resolución.
- Inicialización de DIB, COM y fábrica WIC medidas por separado en el proceso; 60 s de reposo del harness. Las pruebas de limpieza liberan máscaras, scratch y composición en GlyphCanvas, y bitmaps en PNG.

## Comparación adicional con archivos PNG reales

Se ejecuta automáticamente en las pruebas rápida y completa (también desde Studio y la auditoría existente). Cada combinación genera 18 archivos PNG (6 iconos × 3 variantes); 36 en rápida, 630 en completa. Se abre un archivo distinto según el icono/variante mediante `IWICImagingFactory::CreateDecoderFromFilename`, se decodifica y se dibuja con el mismo `StretchDIBits` que las demás rutas. El cierre del decodificador/archivo se incluye en la fase sin caché de aplicación. La escritura y validación previa no cuentan en los tiempos.

| Fila CSV | Operación |
|---|---|
| `png_disk_decode_draw` | Abrir, leer, decodificar, dibujar y cerrar en cada operación. |
| `png_disk_first_cache_fill` | Cargar una vez los seis PNG de la primera variante y conservar los bitmaps. |
| `png_disk_cache_warm_draw` | Dibujar los bitmaps retenidos, sin abrir archivos. |
| `png_disk_accent_decode` / `png_disk_dark_decode` | Leer y decodificar una nueva variante desde archivo. |
| `png_disk_cache_clear` | Liberar los bitmaps retenidos. |

**Importante:** Windows puede servir los datos desde su caché de archivos. Como los PNG se escriben y verifican antes de medir y se leen repetidamente, estos resultados representan acceso a archivos con caché del sistema potencialmente caliente, no una medición garantizada de latencia física de SSD/HDD ni un arranque en frío. No se vacía la caché del sistema ni se requieren privilegios. El disco no interviene en `png_disk_cache_warm_draw`. El CSV añade dos columnas de memoria de GlyphCanvas; los bytes comprimidos de las tres variantes siguen siendo `png_fixture_bytes`. Las pruebas desde RAM conservan sus filas originales.

## Lectura del CSV

`wall_ms`, `cpu_ms` y `us_per_op` son totales y promedio de tiempo transcurrido (no percentiles); comparar filas de igual DPI, tamaño físico y número de operaciones. `mask_hits` y `mask_misses` son deltas de la fase correspondiente, salvo la primera población que parte de cero. `png_fixture_bytes` es la suma de los PNG comprimidos de las tres variantes de color de los seis iconos de ese ensayo, presentes durante ambas rutas. `decoded_pixel_bytes` cuenta exclusivamente los píxeles de PNG retenidos al final de la fase, no la totalidad de la memoria del decodificador ni de la caché del motor. El motor conserva hasta 32 máscaras dinámicas dentro de un presupuesto de cobertura de 128 KiB por workspace. `mask_coverage_bytes` y `mask_composition_bytes` registran el payload al terminar cada fase de GlyphCanvas (cero en las filas que no consultan el workspace); no cuentan metadatos ni DIB. El búfer de composición de iconos grandes es reutilizable y separado del presupuesto de cobertura; la DIB grande de supersampling es transitoria. Se libera el scratch antes de verificar la caché caliente.

`ws_before/after`, `private_before/after`, `gdi_before/after` y `user_before/after` son instantáneas **del proceso combinado**, no picos ni mediciones aisladas de cada arquitectura. WIC, fixtures (incluidas las copias comprimidas en RAM durante la comparación desde archivo) y otras asignaciones del harness pueden estar presentes también en las filas de GlyphCanvas; no atribuir la diferencia completa de memoria a un método. El tiempo CPU de GetProcessTimes tiene resolución limitada; priorizar lotes largos y repetir el ensayo localmente en condiciones iguales. No se mide el arranque de cien procesos independientes ni el tamaño de dos binarios separados. No hay resultados de Windows incluidos; se generarán al ejecutar el benchmark.

## Comparación A/B de composición (v0.8.31)

Cuatro filas adicionales al final de cada configuración: `composition_scalar_only`, `composition_sse2_only`, `composition_scalar_draw`, `composition_sse2_draw`. Se reconstruyen las seis máscaras reales de 4×4 a partir de los niveles de gris sobre negro y se comprueba que cada valor pertenece a los 17 niveles. La composición escalar y SSE2 debe ser idéntica en los 32 bits del búfer y coincidir en RGB con el dibujo directo para los tres temas. Se cronometra la misma máscara, tabla de colores y destino; las filas `draw` incluyen el mismo StretchDIBits; las filas `only` no llaman GDI. No incluyen búsqueda LRU, asignación ni cálculo de geometría. El orden escalar/SSE2 alterna por configuración. Se realizan 100.000 operaciones por fila (48 en rápida). Estas cuatro filas son nuevas y no deben sumarse con los repintados de GlyphCanvas/PNG. Los campos PNG y caché son cero porque no intervienen. El benchmark anterior conserva los mismos modos y tamaños.
