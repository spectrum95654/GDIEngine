# GDIEngine v0.9.10 — motor gráfico nativo

**v0.9.10: avance de desarrollo, pendiente de validación Win32.** [Cambios](docs/ACTUALIZACION_v0.9.10.md) | [Auditoría de pendientes](docs/AUDITORIA_v0.9.10_PENDIENTES.md).

**By Abel Elias Ledo Amachi** · C++17 · Windows x64 (MSVC) · Win32/GDI + GlyphCanvas · biblioteca estática.

Motor gráfico modular para aplicaciones nativas de configuración y administración de hardware. Mantiene la selección de iconos y los 23 módulos anteriores; v0.9.0 añade `composite`, `diagnostics` y `accessibility` (26 módulos opcionales). No incorpora exportación PNG, WIC, GDI+, Direct2D, DirectWrite, .NET, Electron ni WebView2. No añade servicios, procesos residentes ni polling permanente.

La API está en desarrollo: se prioriza la arquitectura del motor sobre la compatibilidad binaria o de código fuente con consumidores antiguos. Recompilar los consumidores.

## Estructura

| Ruta | Contenido |
|---|---|
| `include/` | Cabeceras públicas con los nuevos nombres; `detail/` contiene auxiliares de implementación, no API estable. |
| `src/core/` | GlyphCanvas, primitivas y tema común. |
| `src/controls/` | Entradas, botones, selectores, menús, barras, widgets y tablas. |
| `src/graphics/` | Gráficos e históricos térmicos. |
| `src/desktop/` | Ventanas, diálogos, color, fuentes, bandeja, notificaciones y utilidades. |
| `src/adapters/predator/` | Iconos y widgets específicos de PredatorNative. |
| `src/adapters/list/` | Iconos y widgets de lista procedentes de WUHideNative. |
| `resources/` | Recurso RC opcional del selector de color. |
| `cmake/` | Módulos, selección de iconos, manifiesto de fuentes y targets de desarrollo. |
| `examples/catalogs/` y `examples/demos/` | Páginas reutilizadas por GDIStudio. |
| `tests/portable/`, `tests/win32/`, `tests/cmake/` | Pruebas separadas por plataforma. |
| `examples/studio/` | Studio y benchmark opcionales, fuera de la biblioteca. |
| `tools/` | Scripts PowerShell de auditoría y comparación. |
| `docs/` y `docs/history/` | Auditoría actual y documentación histórica. |
| `.github/workflows/` | CI Windows y portable. |

## Compilación Windows x64

Desde la raíz, con Visual Studio 2022 y SDK de Windows:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DGDI_ENGINE_TESTS=ON -DGDI_ENGINE_BUILD_STUDIO=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
```

GDIStudio.exe reúne los catálogos, demostraciones y benchmark en un solo ejecutable interactivo. Las pruebas automáticas conservan sus ejecutables independientes; los consumidores no los enlazan. El target de biblioteca es GDIEngine; las opciones usan GDI_ENGINE_. Studio está desactivado por defecto e independiente de las pruebas. La biblioteca conserva el runtime estático, optimizaciones de enlace en Release y soporte opcional LTO.

## Integración selectiva

Ejemplo de consumidor CMake (ajustar la ruta local):

```cmake
set(GDI_ENGINE_MODULES "grid;widgets;input" CACHE STRING "" FORCE)
add_subdirectory(GDIEngine)
target_link_libraries(MiAplicacion PRIVATE GDIEngine)
```

El núcleo está siempre disponible. `grid` arrastra `scrollbar` e `input` automáticamente. `controls` incorpora `tooltip` a su cierre de dependencias para la barra de herramientas. Para enlazar únicamente lo necesario, configurar `GDI_ENGINE_MODULES` (`ALL`, `NONE` o lista) y los catálogos `GDI_ENGINE_BASIC_GLYPHS`, `GDI_ENGINE_PREDATOR_GLYPHS`, `GDI_ENGINE_LIST_GLYPHS`, `GDI_ENGINE_ACTION_GLYPHS`. El manifiesto de dependencias es `cmake/GDIModules.cmake`. El selector de color requiere el módulo `color_picker` y `gdi_engine_enable_color_picker(MiAplicacion)`.

## Pruebas portables

```sh
cmake -S . -B build-portable -DGDI_ENGINE_PORTABLE_TESTS_ONLY=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-portable
ctest --test-dir build-portable --output-on-failure
```

Las pruebas portables verifican modelos y manifiestos; no sustituyen la compilación y ejecución Win32.

## Documentación

- [Auditoría y limpieza actual](docs/AUDITORIA_v0.8.14.md).
- [Historial de versiones](docs/history/INDEX.md). Las notas históricas pueden describir APIs sustituidas.

## Compilar únicamente el motor

```powershell
cmake -S . -B build-engine -G "Visual Studio 17 2022" -A x64
cmake --build build-engine --config Release --target GDIEngine
```

Para Studio sin pruebas, añadir `-DGDI_ENGINE_BUILD_STUDIO=ON`. El icono se incorpora como recurso de Studio, no como dependencia de la biblioteca.

## Studio portable (un único EXE)

`powershell -ExecutionPolicy Bypass -File tools/build-studio-portable.ps1`

Compila solamente el target Studio y su biblioteca estática interna, con /MT en Release y los recursos incorporados. La salida para distribuir es `dist/GDIStudio.exe`. No requiere instalador ni DLL propias; utiliza las DLL del sistema Windows 10/11 x64. La biblioteca `.lib` es un intermedio de compilación, no un archivo necesario para ejecutar Studio. Las pruebas CTest se conservan en la compilación de validación separada. GitHub Actions publica únicamente el EXE de Studio una vez superada la validación Windows.

- [Corrección de compilación v0.8.15](docs/FIX_v0.8.15.md).

- [Corrección de arrastre v0.8.16](docs/FIX_v0.8.16.md).

- [Suavizado y encabezado v0.8.17](docs/GRAPHICS_v0.8.17.md).

- [Corrección de encabezado e iconos técnicos v0.8.18](docs/FIX_v0.8.18.md).

- [Panel anclado, carga y esquinas v0.8.19](docs/UI_v0.8.19.md).

- [Composición de esquinas v0.8.20](docs/ESQUINAS_v0.8.20.md).

- [Paleta rectangular, foco reforzado y título regular v0.8.21](docs/UI_v0.8.21.md).

## v0.8.22

Studio conserva el ancho lógico de cada demostración al redimensionar; elimina la captura nativa de atajos y muestra las zonas RGB con relleno completo. `build.yml` publica Release x64 sin esperar a `audit.yml`, que conserva las pruebas exhaustivas y se ejecuta manualmente o con tags `v*`. Los cambios de Win32 necesitan validación real con MSVC.

El progreso indeterminado comparte el temporizador de los indicadores de carga, usa fase temporal y conserva el arco semicircular dentro de la mitad visible. La frecuencia y periodo son configurables; la prueba gráfica y los tiempos de CI quedan pendientes.

La variante de zonas RGB completamente coloreadas reutiliza `paint_button_surface`; las otras variantes configurables y la medición de tiempos en GitHub siguen pendientes. No se ha ejecutado MSVC desde este entorno.

## v0.8.23 — CI rápida y selector RGB universal

- `build.yml` configura `GDI_ENGINE_QUICK_TESTS=ON` y construye Studio y nueve pruebas Win32 principales en una sola compilación Release; las pruebas portables Release se ejecutan en paralelo en Ubuntu. `audit.yml` conserva las pruebas completas, Debug, UBSan, módulos aislados y benchmarks; se ejecuta manualmente o con tags `v*`. Ambos workflows registran tiempos de configuración, compilación y pruebas en el resumen de GitHub. La comprobación de importaciones verifica que Studio no dependa de una CRT dinámica.
- MSVC admite `GDI_ENGINE_MSVC_JOBS` (2 por defecto; 1 desactiva `/MP`). Se mantienen `/O2`, `/GL`, `/LTCG`, `/Gy`, `/Gw`, `/MT` y el enlace modular. No se almacena caché de objetos MSVC sin una prueba de beneficio; los tiempos reales antes/después requieren ejecuciones GitHub comparables.
- `ActionPresentation::sample_color`, `color_style` y `selected` permiten crear un selector de color desde cualquier botón universal. Los estilos son `Full` (predeterminado), `Sample`, `BottomStripe` y `SideStripe`. La rama de color tiene prioridad sobre icono/carga; conserva el color exacto y usa contraste automático, check, borde temático y foco. El adaptador antiguo `draw_color_swatch` delega en la misma primitiva. Studio permite cambiar de estilo en Iluminación RGB y sincroniza zonas, HEX, paleta, vista previa y selectores de color.
- Pruebas Win32 del color y CI/MSVC pendientes de ejecutar en Windows; las pruebas portables verifican geometría de los cuatro estilos en distintas escalas.

## v0.8.24 — recuperación de proporciones

- Se revierte el límite global del lienzo introducido en v0.8.22, manteniendo la invalidación al redimensionar.
- Curvas e histórico: área de referencia de 586 × 386 unidades lógicas (96 DPI).
- Perfiles: 114 × 60, iconos 34; navegación: 114 × 66, iconos 40; separación 4.
- Se mantienen las mejoras de CI, animación, RGB y foco. Pendiente verificar visualmente en Windows; la barra térmica integrada original y el selector Curvas/Historial requieren integración adicional.

## v0.8.25 — GDIEngine

- Renombrado de biblioteca, Studio, namespace, macros, cabeceras, CMake, recursos y workflows. Autor y emblema conservados. Migración incompatible a nivel de nombres: `LedoGDIEngine` → `GDIEngine`, `LedoGDIStudio` → `GDIStudio`, `ledo_gdi` → `gdi_engine`, `LEDO_GDI_` → `GDI_ENGINE_`, `LedoGDI*.hpp` → `GDI*.hpp`. Limpiar el directorio de compilación y retirar las rutas antiguas antes de integrar.
- Referencia: PredatorNative v0.5.85, `apps/PredatorSettings/settings_model.hpp`, `thermal_panel.hpp`, `history_graph.hpp`, `profile_geometry.hpp`. La demostración térmica comparte un espacio de 586 × 386 px para curvas e historial (278 px de alto con opciones desplegadas), barra compacta CPU/GPU/reloj/vistas/ajustes y ocho intervalos. Los ajustes de Studio son demostrativos, no ejecutan control térmico de hardware.
- Se conservan arquitectura gráfica, escalado DPI, compilación modular, workflows rápido y exhaustivo, y datos simulados.

## v0.8.26 — encabezado sin separador

- Se elimina la línea horizontal inferior del encabezado común (`WindowHeader`). El fondo temático ocupa toda su superficie; se mantienen altura, tipografía, iconos, botones, DPI y marco de la ventana. El cambio afecta a las aplicaciones que utilicen el encabezado común y recompilen con esta versión.

## v0.8.27 — alineación de menús de acciones

- Geometría común de filas: 28 px lógicos, margen exterior de 3 px, padding de 10 px, iconos de 16 px, separación de 8 px y carril de flecha de 18 px. Segoe UI normal de 13 px. Se reservan columnas de check, icono y flecha únicamente cuando el nivel las requiere.
- El resaltado usa el marco suavizado existente, y las zonas interactivas coinciden con las filas pintadas. El submenú alinea su primera fila con la fila activa del padre; conserva apertura a la izquierda y ajuste a los límites del monitor.
- Pruebas portables de geometría a 96–288 DPI y prueba Win32 de anclaje. Se conserva la altura de fila de los separadores, el modelo de navegación, la API y el sistema de temas.

## v0.8.28 — espacio superior de Studio

- Se conserva el encabezado común de 32 px lógicos sin línea separadora. La navegación lateral empieza 4 px debajo del encabezado, en lugar de 8; la navegación compacta reduce su margen de 5 a 3 px y su bloque de 43 a 39 px.
- Las páginas de Studio aprovechan 4 px lógicos del margen vacío superior (2 px en Scrollbars). La ventana de contenido sigue debajo del encabezado; se conserva la geometría interna de cada página y se descuenta el margen de los rangos de desplazamiento. No se modifica la biblioteca gráfica ni las dimensiones de controles o gráficas.
- La prueba de arranque de Studio comprueba el tamaño de página y su posición dentro del viewport al redimensionar. Validación visual y MSVC pendientes en Windows.


## v0.8.29 — caché adaptable de GlyphCanvas

- `IconWorkspace` (ruta de iconos básicos `draw` con workspace explícito) conserva hasta ocho máscaras de cobertura independientes del color. Reserva exacta bajo demanda, desde 1 hasta 256 px físicos; no precarga iconos. Presupuesto predeterminado de cobertura: 128 KiB por workspace, no preasignados. Reemplazo LRU; si una máscara no cabe o falla una asignación, se dibuja sin caché.
- `IconWorkspace cache;` conserva el uso habitual. `IconWorkspace cache(16*1024);` o `set_cache_budget(bytes)` permiten limitar el presupuesto; cero desactiva la caché. `coverage_bytes()` y `composition_bytes()` informan los payloads vivos; no incluyen metadatos ni DIB. `clear()` libera máscaras, scratch y composición y reinicia estadísticas; `release_scratch()` libera scratch y composición sin invalidar máscaras. Recompilar consumidores por cambio de layout.
- El supersampling de tamaños mayores a 32 px usa una DIB transitoria, no retenida. El repintado de máscaras de hasta 32 px utiliza 4 KiB de pila; tamaños superiores usan un único búfer de composición de 32 bits asignado al mayor tamaño solicitado desde la última liberación (hasta 256 KiB), aparte del presupuesto de cobertura. El scratch pequeño puede conservar hasta 64 KiB. No se añaden objetos GDI por máscara, hilos, temporizadores, decodificadores ni precarga.
- La mezcla RGB en un hit usa una tabla local de 17 colores (0–16 muestras de cobertura) con la misma aritmética entera que la rasterización. El benchmark de PNG mantiene los seis iconos, dimensiones, colores, métodos y operaciones sin caché; ahora mide 100.000 repintados por método en las 35 combinaciones, incluidas las de más de 32 px, y exige cero fallos tras la población. Añade dos columnas de bytes de máscaras y composición. Comparar `us_per_op` para las antiguas filas de 2.000 operaciones de tamaños grandes.
- Prueba portable de presupuesto, LRU, asignación exacta y liberación. Prueba Win32 ampliada para igualdad RGB, cambios de color, tamaños 34–256 px, liberación y recursos GDI. La aceleración real y la compilación MSVC deben verificarse en Windows. No se cambia el diseño de Studio ni se añade caché implícita a los iconos especializados que dibujan directamente con `GlyphCanvas` (por ejemplo, las tarjetas de PredatorNative).

## v0.8.30 — caché compartida y composición

- Las familias monocromáticas del motor comparten una caché perezosa por hilo de interfaz (32 entradas, presupuesto de máscaras de 128 KiB por workspace, sin precarga ni DC/DIB de supersampling retenida en la caché compartida). La API `shared_icon_workspace()` permite consultar estadísticas, ajustar el presupuesto o liberar memoria con `clear()`. Las aplicaciones pueden seguir proporcionando un workspace explícito. `draw(..., nullptr)` conserva su comportamiento sin caché para mediciones; `draw_ui_glyph` usa la compartida.
- Clave por familia, variante, rejilla, trazo y tamaño físico; los colores se componen desde la misma cobertura. Las variantes dinámicas (batería, expandido, restaurar) no colisionan. Los iconos compuestos conservan sus capas y posiciones. CircleCheck (detalle blanco) conserva el camino directo. Los pintores externos pueden usar `draw_ui_glyph` o mantener su propia política.
- Reutilización de la última tabla RGB de 17 niveles por workspace; reducción de las operaciones de composición también en rasterización fría. Se conserva 4×4 y el redondeo de los canales. Los 128 KiB limitan la cobertura, no metadatos ni el búfer BGRA reutilizable. El número de entradas sube de 8 a 32 para no expulsar inmediatamente iconos de distintas familias. No hay cambios de PNG, dependencias, controles o distribución.
- Validación de claves, LRU, colores y presupuesto en pruebas portables; prueba Win32 de equivalencia de píxeles, variantes y aciertos de caché compartida. El rendimiento real y las pruebas Win32 deben verificarse en Windows.

- El benchmark general de Studio añade `specialized_uncached` y `specialized_cache_warm`, con cinco iconos de navegación (40 px) y cinco perfiles (34 px), 2.000 cuadros por fase y tres DPI; exige 20.000 aciertos y cero fallos después del calentamiento. El benchmark PNG conserva el protocolo de v0.8.29.

## v0.8.31 — composición SSE2 de máscaras

- La composición caliente usa ocho píxeles por iteración SSE2 en x64 a partir de 128 píxeles de superficie; la fórmula, el redondeo y el formato BGRX son idénticos a la tabla escalar. No se añaden buffers, metadatos, asignaciones, dependencias ni detección de CPU en tiempo de ejecución. Las máscaras, LRU, límite de 128 KiB, geometrías, 4×4 y rasterización fría permanecen intactos.
- `GDI_ENGINE_SCALAR_COMPOSITION=ON` permite compilar la biblioteca con la ruta escalar de referencia para A/B. Por defecto SSE2 está activo; se mantiene el camino escalar para superficies pequeñas y cola de menos de ocho píxeles.
- Prueba portable de equivalencia exacta, todos los niveles y pares de canales, tamaños impares y límites de escritura. El comparador Windows añade cuatro filas de composición para cada DPI/tamaño, con las mismas máscaras reales, colores, buffer y blit, sin cambiar el protocolo de las filas anteriores. Resultados MSVC/GDI pendientes.

### Complemento experimental: comparación de transferencias GDI

`GDI_ENGINE_TRANSFER_BENCHMARK=ON` habilita el ejecutable independiente `gdi_engine_transfer`, con pruebas de StretchDIBits, SetDIBitsToDevice y BitBlt+DIBSection usando el mismo SSE2. El workflow de auditoría lo compila y publica con CSV y lanzador; el benchmark no se enlaza con el build rápido ni con la biblioteca. Protocolo y ejecución local: [tests/gdi_transfer/README.md](tests/gdi_transfer/README.md). En v0.8.32 se seleccionó BitBlt para GlyphCanvas; las otras rutas se conservan únicamente en esta herramienta de auditoría.


## v0.8.32 — transferencias BitBlt sin respaldo en GlyphCanvas

- Todas las rutas de GlyphCanvas (hits, misses, dibujo sin caché y detalle blanco) transfieren con `BitBlt(SRCCOPY)` desde DIBSection top-down de 32 bits. Sin StretchDIBits/SetDIBitsToDevice como alternativa y sin rasterización directa degradada al destino. Si no se puede crear la superficie o transferir, no se intenta otro backend. No se modifica la API pública de dibujo (void).
- Un único DC y DIB de composición por workspace, perezoso, reutilizable y de capacidad creciente hasta 256×256 (256 KiB de píxeles), independiente de las máscaras LRU de 128 KiB. Sustituye al búfer heap y al array de pila de la composición caliente. SSE2 escribe directamente respetando el stride real, sin copia adicional; la rasterización fría compacta el resultado en la esquina superior izquierda de su DIB 4×4 existente. El scratch de supersampling sigue siendo transitorio salvo la política explícita anterior para tamaños pequeños.
- `GdiFlush` antes de modificar píxeles reutilizados y antes de liberar recursos. `composition_bytes()` informa el payload de la DIB de composición, incluido para tamaños de hasta 32 px; no incluye el overhead GDI ni el scratch. `release_scratch()` y `clear()` liberan ambos pares DC/bitmap; los hits no asignan si la capacidad es suficiente. Dos objetos GDI vivos adicionales por workspace caliente; no son una fuga. Recompilar todos los consumidores por cambio de layout. Sin AVX, hilos, polling, nuevos enlaces o dependencias.
- Las rutas de escalado del selector de color y otros controles no GlyphCanvas quedan fuera de este cambio. Los benchmarks mantienen StretchDIBits/SetDIBitsToDevice como controles experimentales, no como fallback. La comparación GlyphCanvas vs PNG mantiene el camino PNG anterior y permite medir el efecto de la migración; la comparación aislada SIMD conserva el protocolo original.
- Pruebas portables de stride, padding, tamaños impares y equivalencia SSE2; pruebas Win32 de RGB, recorte, reutilización, tamaño de composición y recuperación de objetos. Compilación MSVC, pruebas de ventanas y benchmark real pendientes de ejecutar en Windows.

## v0.8.33 — tamaño automático de FloatingNotice

`FloatingNoticeConfig::auto_width` y `auto_height` son optativos e independientes (false por defecto). Se miden los textos copiados con las fuentes de dibujo y DPI del propietario una vez al abrir; se incluyen icono, cierre, márgenes y espacio de acción/progreso. El ancho automático parte de 220 DIP y se limita a 800 DIP y al área de trabajo; la altura se adapta al texto envuelto, hasta 600 DIP y el área disponible. En espacios reducidos o textos muy largos se conserva el recorte existente. GDIStudio usa ambas opciones en Acerca de. Las dimensiones manuales y TextToast/OSD conservan su comportamiento.

## v0.8.34 — integración PredatorNative, etapa 1

- Métricas tipográficas compartidas: Segoe UI Regular 12 px; títulos 14 px, créditos 11 px y valores 22 px. Los consumidores pueden seguir pasando fuentes propias mediante las API existentes.
- Márgenes de popup: 4 px más borde de 1 px, escalados por DPI; pintura, hit-test y scroll alineados. El marco reutiliza el renderizador suavizado de controles. La región exterior Win32 sigue siendo binaria: la composición alfa con el escritorio queda pendiente.
- Sexta tarjeta Predator (Térmico, índice 5), sin renumerar las cinco anteriores. GDIStudio muestra las seis tarjetas.
- Pruebas portátiles de tipografía y geometría de popup. Pendiente validar en Windows x64, auditar el resto de controles, temas, DPI, recursos y OSD; no constituye cierre de los puntos 31–44.

## v0.8.35 — repintado localizado y refinamiento de matrices y menús

- 45: arrastre de sliders simple y doble con notificación en vivo y repintado encolado, sin `UpdateWindow` por movimiento. GDIStudio invalida solo las zonas dependientes y reutiliza `paint_frame` para tarjetas, RGB y telemetría. Progreso y rango no repintan toda la página. Curvas reutilizan el búfer existente; RGB evita reescribir campos/validación sin cambio.
- 59: `create_input(..., InputAlignment::Center)` permite centrado optativo; la matriz de configuración lo aplica a sus 20 campos. Se conserva el API anterior, stepper, navegación y centrado vertical existentes.
- 34/60: borde común de popup reforzado con mezcla del 28 % hacia el color de texto del tema; alto contraste usa texto del sistema. Se mantienen radio, padding, clipping y suavizado de 0.8.34.
- Pruebas nativas añadidas/actualizadas para alineación, notificaciones, invalidación y color del borde. Pendiente ejecutar Windows/MSVC y comprobar visualmente y con métricas de recursos; la composición alfa externa no se modifica.

- Progreso y variantes: los 14 indicadores de GDIStudio reciben cambios de valor solo cuando varía el slider; no invalidan la página al cambiar valor, modo, estado o habilitación. Todas las formas usan el doble búfer existente `paint_frame` en `WM_PAINT`, con la misma lógica de animación y sin temporizadores nuevos. Prueba nativa de invalidación local y ausencia de repintado con valor repetido.

## v0.8.36 — OSD y cabecera compacta

- `TextToast::show_battery(reference, percent, charging)` y `show_als(reference, enabled)` reutilizan la ventana OSD existente. El anfitrión proporciona el estado real; Studio usa datos de demostración.
- `FloatingNotice` invalida solo la barra cuando cambia un porcentaje visible y compone con `paint_frame`; conserva posición y apilamiento.
- `HeaderConfig::tooltips` vale `false` por defecto; `set_gdi_engine_tooltip` sigue siendo una API de activación explícita.
- Cabecera: 28 DIP, icono 22, botones 26×24, glifos 14, radio 6. `WindowHeader::content_top()` devuelve el origen de contenido de 30 DIP (28+2). Los anfitriones deben usar esta métrica, no un desplazamiento absoluto anterior.
- La paleta común diferencia hover, selección, pulsación, foco y deshabilitado. Se mantiene el foco reforzado y el tratamiento de alto contraste.
- Ver `docs/AUDITORIA_v0.8.36.md` para el alcance de auditoría y las verificaciones aún necesarias en Windows.

## v0.8.37 — OSD unificados y redimensionamiento interactivo

- `GDIOsdModel.hpp` conserva los identificadores originales 0–12, batería/ALS 13–16 y añade Bloq Despl 17–18. `GDIOsd.hpp` dibuja los 19 estados, en ambos temas, con la misma paleta, marco y métricas. Nombres de 14 DIP, estados de 12 DIP, solo números de 22 DIP; Segoe UI Regular, superficie 156×156 DIP y reborde de 1 DIP.
- `TextToast::show_osd(owner, OsdState::Eco, 0, 1000)` muestra un estado con el tema del propietario. `show_battery`, `show_als` y `show_scroll_lock(owner, enabled)` usan ese mismo pintor; si no hay propietario con tema explícito, se usa claro. El código de la aplicación aporta los estados reales; GDIEngine no consulta hardware ni teclado. Se conserva `show_icon` para callbacks externos. El callback histórico `draw_osd_surface` mantiene su tema oscuro predeterminado (no recibe HWND); para heredar el tema y añadir Despl, utilizar `show_osd`.
- `LiveLayoutScope`: activar en el anfitrión mientras procesa `WM_SIZE` entre `WM_ENTERSIZEMOVE` y `WM_EXITSIZEMOVE`. Los controles siguen cambiando tamaño inmediatamente pero se evita el `UpdateWindow` implícito de `MoveWindow(..., TRUE)`. `ChildLayoutBatch` agrupa hermanos independientes y omite geometrías/visibilidad que no cambian; hacer `commit()` antes de consultar los nuevos rectángulos. No deshabilita el redibujo. GDIStudio lo utiliza en el encabezado y la navegación.
- `paint_frame` compone la zona sucia conservando coordenadas y el clip del destino. Superficie temporal de máximo 4 194 304 píxeles (aprox. 16 MiB a 32 bits en el peor caso, no retenida); si no se puede reservar o excede el límite utiliza dibujo directo. No se añade un bitmap permanente de ventana.
- Ver `docs/AUDITORIA_v0.8.37.md` para resultados y validación pendiente en Windows x64.

## v0.8.38 — Ajuste de escala OSD

- Se conservan los 19 estados, las geometrías originales y el recuadro de 156 × 156 DIP; iconos Predator/Despl de 96 DIP y batería/ALS de 80 DIP (proporción visual aprobada). Ambos centrados en y=55 DIP, sin deformación.
- Nombre, estado, porcentaje y OSD genérico de texto: Segoe UI Regular de 14 DIP. Se reutiliza una sola fuente por repintado de OSD. Las bandas de texto se desplazan por debajo de los iconos para impedir solapamientos. Los demás componentes mantienen sus tamaños anteriores.
- Sin modificaciones de las APIs, temporización, temas, lógica de teclas ni redimensionamiento. No se cambian los trazados originales. Pruebas portátiles de métricas, márgenes y separación a 96/120/144/192 DPI.
- Validación local: 25 pruebas portátiles C++17 con GCC. Compilación/validación visual con MSVC/Windows aún pendiente.

## v0.8.39 — Compatibilidad de encabezados Win32/RPC

- Se renombra el búfer local `small` de `GDISmoothControls.hpp` para evitar su expansión a `char` cuando el consumidor incluye RPC/COM previamente (MSVC C2187).
- La prueba rápida Win32 incluye RPC antes de los encabezados públicos del motor para detectar regresiones. Sin cambios de API, geometría, temporización, renderizado ni binarios de PredatorNative.
- El consumidor PredatorNative v0.5.92 obtiene esta corrección al volver a configurar contra la rama main.

## v0.8.40 — Unificación compacta y reutilización de componentes

- Switch visible común de **40 × 20 DIP**, tanto en `create_toggle` como en `DrawContext::toggle`. Centrado en el área de dibujo (o alineado a la izquierda cuando hay texto en el control nativo), conservando la zona de interacción del anfitrión. Si el área es insuficiente, se reduce manteniendo la proporción. Sin cambio de notificaciones ni estados. El control nativo utiliza el doble búfer de `paint_frame`.
- Fila desplegada común de **20 DIP** para combo, menú de acciones, submenús y selección múltiple. Se conserva el ancla de combo de 27 DIP, fuentes, borde, scrollbar y padding. Geometría y hit-test usan la misma métrica.
- Corrección óptica de los glifos Predator Térmico y GPU de tamaño físico >=24 px, manteniendo sus trazados y los trazos pequeños. El GPU básico comparte el ajuste. Se aumenta la proporción del ventilador en el glifo Máximo, sin nuevos recursos ni iconos duplicados.
- `WindowHeader::set_status(NoticeKind, texto)` añade un mensaje opcional con icono coloreado existente, en la misma fila; copia el texto (hasta 127 caracteres), no crea una ventana ni temporizador. El estado se oculta antes de comprometer título o botones. Un mensaje vacío lo retira; un estado idéntico no invalida. Studio lo demuestra al cambiar de tema.
- `ColorPickerPanel::update_color(color)` reutiliza el mismo HWND lateral, sincroniza HEX/RGB/HSV y descarta la edición no aceptada sin invocar el callback ni reubicar el panel. Studio lo demuestra al cambiar zona con el selector abierto. La aplicación conserva su responsabilidad de seleccionar el destino y decidir cuándo aceptar. `open()`, `close()` y el selector modal mantienen su semántica.
- Ya existían el encabezado compacto, fuentes Regular, `create_log_view` con selección/copia, progresos, selector lateral, `LiveLayoutScope` y `ChildLayoutBatch`. No se duplican. El rediseño del instalador y el cambio de uso del selector en PredatorNative pertenecen a esa aplicación.
- Validación: 25/25 pruebas portátiles C++17 (GCC). Se añadieron comprobaciones Win32 de pintura, estado del encabezado, geometría de filas y estabilidad del HWND del selector; MSVC/GDI y validación visual en Windows pendientes. Ver [auditoría](docs/AUDITORIA_v0.8.40.md).

## v0.8.41 — Fondo de contenedor en encabezado

- WindowHeader respeta el fondo explícito del contenedor establecido mediante `set_container_background` en la pintura del encabezado y esquinas de sus botones. Sin cambiar la paleta por defecto, colores de los botones, tema oscuro ni aplicación sin override. Se añade prueba Win32 de esquinas y restauración del fondo.
- 25/25 pruebas portables existentes; verificación visual/Win32 pendiente.

## v0.8.42 — Ajustes visuales comunes (primera etapa)

- Selección persistente de acciones normales, independiente de la pulsación.
- Avisos del encabezado centrados cuando hay espacio.
- Contorno de menús emergentes y tarjetas Predator; selector de color más compacto.
- OSD sin cambios. Validación nativa Windows pendiente.

## v0.8.43 — Uniformidad de iconos y repintado de switch

- Trazo común de 1/20 del tamaño del icono, conservando las coordenadas originales mediante una escala lógica de 20. OSD y emblemas excluidos.
- Supresión del dibujo nativo intermedio del botón switch durante cambios de estado; repintado local diferido.
- Pruebas de regresión para transiciones del switch y exclusiones del trazo. Validación visual y compilación MSVC pendientes.

## v0.8.45 — Entrada unificada del slider y borde de popups

- Rueda vertical/horizontal y teclado: pintura GDI propia, sin renderizado intermedio del Trackbar. Rueda positiva, derecha y arriba incrementan; rueda negativa, izquierda y abajo decrementan. Se acumulan deltas parciales por eje y se respeta `TBM_SETLINESIZE`. Page Up/Down respetan `TBM_SETPAGESIZE`; Home/End llevan a los extremos. Un `WM_HSCROLL` por cambio efectivo, sin notificación redundante al alcanzar un límite.
- Región de menús y ComboBox ajustada al último píxel derecho e inferior; avisos flotantes reutilizan el borde y la región comunes. Radio, padding y espesor se conservan.
- Panel interactivo `show_popup_panel`: aloja controles nativos y callbacks de aplicación, reutiliza marco y región, se ajusta al monitor, conserva el foco al abrir un menú hijo y se cierra con Escape o al perder la activación. La aplicación conserva la lógica del contenido y scroll. No redimensiona la ventana anfitriona.
- Sin nuevos timers, procesos o dependencias. Las pruebas de Windows están incluidas; la validación visual requiere Windows x64.

## v0.8.44 — Selector de colores y extremos del slider

- Selector HSV: objetivo de 190 DIP, separación preferida de 8 DIP, paleta de dos filas y 12 DIP antes de las acciones. Se conservan dimensiones exteriores y botones; los espacios se adaptan al espacio disponible.
- Slider Win32: geometría común para dibujo y ratón, recorrido limitado al área donde cabe el círculo completo. Se conserva `TB_THUMBTRACK` / `TB_ENDTRACK`, sin temporizadores ni cambios de comportamiento de los consumidores.
- PredatorNative debe procesar `TB_THUMBTRACK` para aplicar brillo físico durante el arrastre; el motor ya emitía esa notificación.

## v0.8.46 — Catálogo ampliado

76 entradas básicas adicionales; misma geometría nativa y grosor uniforme. Ver [catálogo de nuevos iconos](docs/ACTUALIZACION_v0.8.46.md). Selección individual mediante `GDI_ENGINE_BASIC_GLYPHS`.

## v0.8.47 — Iconografía de sistema

14 nuevas entradas `Glyph`, 127 básicas, 56 Predator y 17 de listas (200 entradas; 12 acciones semánticas adicionales). Mismo trazo uniforme y caché. [Detalle](docs/ACTUALIZACION_v0.8.47.md).

## v0.9.1 — Corrección de repintado

- [Cambios y validación pendiente](docs/ACTUALIZACION_v0.9.1.md).

## v0.9.0 — Ampliación de componentes y diseñador visual

- [Nuevos componentes, gráficos y APIs](docs/ACTUALIZACION_v0.9.0.md).
- [Guía del diseñador de interfaces](docs/DISENADOR_v0.9.0.md).
- [Validación, compatibilidad y pendientes de Windows](docs/VALIDACION_v0.9.0.md).

GDIStudio incorpora las páginas **Componentes v0.9** y **Diseñador visual**. La generación de código y los datos del diseñador no se enlazan automáticamente a las aplicaciones consumidoras.

Compilación portátil: `cmake -S . -B build-portable -DGDI_ENGINE_PORTABLE_TESTS_ONLY=ON -DCMAKE_BUILD_TYPE=Release`. Compilación Windows: `cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DGDI_ENGINE_BUILD_STUDIO=ON -DGDI_ENGINE_TESTS=ON`.

## v0.9.2 — Superficies DIB reutilizables

- Infraestructura `DibSurface` común, ahora rectangular y compatible con la API cuadrada de GlyphCanvas. `paint_frame` y `paint_region` usan DIBSection top-down de 32 bits y `BitBlt`, con cachés por hilo, no por HWND.
- Controles personalizados y páginas de Studio que aún pintaban directamente pasan por el doble búfer regional. Se mantienen `WM_PRINTCLIENT` y los pintores directos para composición en un HDC externo.
- Raster de controles suaves y trazos alfa comparten la infraestructura. SSE2 de GlyphCanvas permanece intacto; no se vectoriza a la fuerza el muestreo multicolor ni se sustituye `AlphaBlend` por una copia opaca.
- Límites, excepciones, liberación y validación: [ACTUALIZACION_v0.9.2.md](docs/ACTUALIZACION_v0.9.2.md).

## v0.9.3 — Ciclo de vida DIB

- Liberación diferida de superficies activas, descarte ante fallo de RestoreDC y auditoría estricta de recursos por fase.
- [Diagnóstico y validación](docs/ACTUALIZACION_v0.9.3.md).

## v0.9.4 — Verificación de destrucción GDI

- Comprobación de resultados de DeleteDC/DeleteObject, reintento de liberaciones fallidas y pruebas con recuentos exactos.
- [Diagnóstico y validación](docs/ACTUALIZACION_v0.9.4.md).

## v0.9.5 — Referencia nativa de recorte GDI

- Aísla la diferencia de objetos del recorte complejo mediante Win32 directo; mantiene recuentos exactos en ciclos completos del motor.
- [Diagnóstico y validación](docs/ACTUALIZACION_v0.9.5.md).

## v0.9.6 — Verificación geométrica del recorte

- Corrige la condición excesivamente estricta de la referencia Win32 y registra el retorno de IntersectClipRect. Comprueba los 8000 píxeles del destino por ciclo nativo y del motor, conserva los recuentos exactos y no modifica el renderizador.
- [Diagnóstico y validación](docs/ACTUALIZACION_v0.9.6.md).

## v0.9.7 — Cobertura de gráficos y diseñador ampliado
- Gráficos avanzados con cobertura 4×4, radios analíticos, composición SSE2 y DIB reutilizable. Barras y matrices alineadas a píxeles.
- Diseñador: 56 tipos en 8 categorías, tamaños de lienzo seleccionables, exportación C++ y compatibilidad con documentos anteriores.
- [Cambios, alcance y validación](docs/ACTUALIZACION_v0.9.7.md).

## v0.9.8 — Diseñador y componentes técnicos

- Catálogo ampliado a 63 tipos; edición múltiple, grupos, anclajes, guías, iconos y plantillas.
- Exportación de proyectos C++ con CMake, GitHub Actions y configuración INI; auditoría de compilación de proyectos generados.
- Presupuestos de caché DIB configurables dentro de los límites anteriores; estadísticas por rol.
- [Cambios y uso](docs/ACTUALIZACION_v0.9.8.md) · [Auditoría de los 52 puntos, incluidos los requisitos pendientes](docs/AUDITORIA_v0.9.8_52_PUNTOS.md).

## v0.9.9 — Catálogo completo y herramientas visibles

- Inicio de Studio en una galería de 70 tipos y 10 categorías con muestras nativas interactivas y medición bajo demanda.
- Casilla redondeada, cuatro contenedores reutilizando GDIEngine, calendario mensual e intervalo de fechas.
- Diseñador con herramientas visibles y desplazamiento independiente del lienzo sin escalado de bitmap.
- Editor de ocho colores semánticos con archivo de paleta y exportación C++.
- [Cambios y limitaciones](docs/ACTUALIZACION_v0.9.9.md) · [Auditoría individual](docs/AUDITORIA_v0.9.9_52_PUNTOS.md).
