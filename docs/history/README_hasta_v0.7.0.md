> Documento histórico: identificadores actualizados a la nomenclatura v0.8.0; los resultados y fechas corresponden a su versión original.

# LedoGDIEngine v0.7.0 — candidata de desarrollo

## v0.7.0 — controles gráficos avanzados

By Abel Elias Ledo Amachi. Base v0.6.1. Los 12 puntos aprobados reciben código nuevo o ampliaciones. 23 módulos opcionales; no se incorpora WIC, GDI+, Direct2D ni exportación PNG. Compilación estática MSVC x64 objetivo, C++17, GDI + GlyphCanvas. **17/17 pruebas portables Release y 17/17 Debug con UBSan**. Las pruebas Windows nuevas están escritas pero no ejecutadas. `create_tabs` ahora es un control propio, con compatibilidad parcial TCM; `create_native_tabs` conserva la implementación anterior. Recompilar todos los consumidores, especialmente por el campo adicional de `Theme`. Véase [API, alcance y validación](VALIDACION_v0.7.0.md).

## v0.6.1 — consolidación sobre v0.6.0

By Abel Elias Ledo Amachi. Se añaden 23 módulos opcionales en total (nuevo `grid`, depende de `scrollbar`), stepper GDI sin UpDown, pintura GDI de pestañas y expandibles, búsqueda, captura nativa de atajos, pintores de estado/progreso circular y gráficos genéricos. Grid consume solo datos visibles mediante callback. Conserva tabla ListView antigua para compatibilidad. El catálogo muestra una tabla virtual de 100 000 registros. No se incluye ninguna dependencia gráfica externa ni temporizador permanente; la repetición del stepper usa timer transitorio mientras se mantiene pulsado.

**Resultado local:** 16/16 pruebas portables Release y 16/16 Debug con UBSan. MSVC, controles Win32, rendimiento real e integración siguen sin validar. Consultar [API, estado real de los 51 puntos y verificación](VALIDACION_v0.6.1.md). Los apartados de versiones anteriores describen su estado histórico, no el actual. Para la tabla nueva seleccionar `grid` (incluye `scrollbar`); para las APIs anteriores seguir usando sus módulos. No usar mensajes UDM_* con el nuevo stepper.

## v0.6.0 — ampliación y consolidación

By Abel Elias Ledo Amachi. C++17, MSVC x64, Win32/GDI + GlyphCanvas. Base v0.5.8. **Candidata, no versión estable**. Resultado portable local: 15/15 Release y 15/15 Debug con UBSan. No se ha ejecutado MSVC, Win32 o GitHub Actions desde este entorno. Consultar [matriz de 46 puntos y validación](VALIDACION_v0.6.0.md).

- `input`: las flechas UpDown conservan su semántica nativa pero se pintan con GDI. `attach_decimal_stepper`, `read_decimal_input`, `set_decimal_input` operan en unidades enteras escaladas (hasta 6 decimales, coma o punto; salida con punto). `set_input_icon` admite pintor prestado y reserva espacio al inicio del EDIT. No se cambia la API numérica anterior.
- `widgets` (nuevo módulo independiente opcional): `create_radio`, `create_progress`, `create_tabs`, `create_table`, `sort_table`, `create_multi_list`, `create_expandable`, `sync_expandable`. Radio/progreso usan GDI y semántica nativa. Pestañas, tablas y botón expandible mantienen aspecto nativo; ListView tiene barras internas del sistema. No sustituye las filas personalizadas WUHideNative. Las páginas, etiquetas accesibles y layout son responsabilidad del host.
- `popup_context_menu` comparte motor de menú, recibe un POINT de pantalla. En WM_CONTEXTMENU con teclado (-1,-1), el host debe proporcionar un punto de su control. No hay cascadas laterales.
- `window` y `tooltip`: encabezado comparte la asociación automática de tooltips. Cambio de layout de `WindowHeader`: recompilar todos los consumidores, no mezclar objetos de versiones anteriores. `set_ledo_gdi_tooltip_theme` permite fijar paleta local. Se reduce la reserva de texto por tooltip de hasta 512 caracteres a la longitud real copiada (hasta 511 más terminador).
- `effective_window_theme` consulta contraste alto; no cambia las funciones constexpr previas. Cobertura de contraste alto parcial.
- `place` evita mover/redibujar hijos con geometría idéntica. El pincel EDIT sólo se recrea si cambia su color. Se mantiene la caché de iconos acotada, sin cachés adicionales permanentes.
- Grafo de 22 módulos en `cmake/LedoGDIModules.cmake`, tests portables de cierre transitivo. `ledo_gdi_control_catalog.exe` es un segundo catálogo de desarrollo, independiente de `ledo_gdi_catalog.exe` (iconos). GitHub Actions compila `widgets` aislado y recopila métricas smoke; `tools/compare-benchmark.ps1` compara dos CSV de la misma máquina.

Ejemplo decimal (el host reserva IDs distintos y vuelve a colocar los HWND al cambiar layout/DPI):

```cpp
#include "LedoGDIInput.hpp"
using namespace ledo_gdi;
HWND edit = create_input(parent, 100, L"25.50", false);
if (edit && attach_decimal_stepper(edit, 101, 2, -10000, 10000, 25)) {
    place_numeric_stepper(edit, RECT{10, 10, 210, 42});
    int units = 0;
    if (read_decimal_input(edit, 2, -10000, 10000, units)) {
        // 2550 unidades representan 25.50; paso 25 representa 0.25.
    }
}
```

Selección: `-DLEDO_GDI_MODULES="input;widgets"`. Los módulos e iconos omitidos no se incorporan por defecto a ese build selectivo salvo dependencias explícitas. No se añade un servicio, un proceso residente ni un motor gráfico externo. La integración de los siete consumidores sigue pendiente.

---

## v0.5.8 (histórico)

## Cambios de esta versión

- `popup`: `PopupItem` admite `children` y `child_count` al final de la estructura. Hasta 8 niveles y 4096 entradas totales, con validación previa acotada. Los niveles reutilizan una sola ventana y una sola scrollbar cuando es necesaria. Volver mediante fila «Volver», izquierda o Escape; derecha, Enter o espacio abren una rama. El resultado continúa siendo el ID de la hoja o 0 al cancelar. Se conservan los inicializadores anteriores **a nivel de fuente**; debido al cambio de tamaño de `PopupItem`, recompilar las aplicaciones que enlacen la nueva biblioteca (no mezclar objetos antiguos).
- `popup`: al cambiar la selección se invalidan únicamente las filas anterior y nueva, y el pintor omite filas fuera de la región GDI de actualización. Al cambiar nivel, tema o desplazamiento se invalida el panel completo. Las ventanas emergentes se cierran al recibir un cambio de DPI para que el host pueda abrirlas nuevamente con la nueva escala. El menú usa un panel por nivel, no cascadas laterales ni apertura automática por hover.
- `input`: `attach_numeric_stepper` añade un UpDown nativo como hermano del EDIT y `place_numeric_stepper` distribuye ambos en un rectángulo. Rangos con signo, saturación sin desbordamiento, pasos positivos configurables, flechas arriba/abajo y notificación EN_CHANGE del EDIT. Entrada inválida: el primer paso parte de cero limitado al rango. No cambia el contrato de los campos existentes. El UpDown conserva su apariencia del sistema (no es un nuevo pintor de LedoGDIEngine); no tiene un tab stop adicional y su posición se sincroniza con el valor válido del EDIT. Cuando se destruye el EDIT se destruye el UpDown asociado. El host debe llamar de nuevo a `place_numeric_stepper` al cambiar el layout o DPI. No sustituye la validación al confirmar manualmente.
- `tooltip`: `set_ledo_gdi_tooltip(hwnd, texto)` instala o actualiza ayuda automática, copia hasta 511 caracteres; `nullptr` o cadena vacía retira la asociación. Exclusivamente HWND del hilo de UI. TrackMouseEvent gestiona el hover; se cancela al abandonar, pulsar, perder foco, cambiar tema/DPI, mover/ocultar el control o su propietario y al destruir el control. Sin temporizador propio ni registro global. La API manual anterior sigue disponible y el encabezado existente no se ha migrado para evitar cambios de comportamiento. No mezclar ambas formas de tooltip en el mismo control.
- No se añade ningún módulo opcional, proceso, servicio, renderer ni dependencia externa. `tooltip` usa comctl32 para el subclass nativo; `input` ya lo utilizaba. Las flechas numéricas aprovechan el control estándar UpDown, cuya repetición al mantener pulsado la gestiona Windows.
- Pruebas nuevas: modelo portable (aritmética saturada, navegación y filas visibles); pruebas Win32 de input, popup y tooltip, y compilación selectiva individual configurada en GitHub Actions. La ejecución portable Release local superó 13/13 pruebas. Las pruebas Win32 están escritas pero no ejecutadas aquí; no se ha validado MSVC ni la interacción real. No se ha medido RAM/CPU en Windows ni probado DPI físico multimonitor, lectores de pantalla o accesibilidad UI Automation completa. No se han modificado consumidores.

### Ejemplos de integración

```cpp
#include "LedoGDIInput.hpp"
#include "LedoGDIPopup.hpp"
using namespace ledo_gdi;

// ID independiente para cada HWND; el host mantiene la etiqueta accesible.
HWND edit = create_input(parent, 100, L"50", true);
if (edit && attach_numeric_stepper(edit, 101, 0, 100, 2)) {
    place_numeric_stepper(edit, RECT{10, 10, 210, 42});
    set_ledo_gdi_tooltip(edit, L"Valor de 0 a 100");
}

// Datos prestados: mantener vivos hasta que popup_menu retorne.
const PopupItem exportar[] = {{201, L"CSV"}, {202, L"TXT"}};
const PopupItem acciones[] = {
    {0, L"Exportar", true, false, nullptr, exportar, 2},
    {203, L"Restaurar"}
};
unsigned action = popup_menu(anchor, acciones, 2);
```

### Validación pendiente en Windows x64

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DLEDO_GDI_TESTS=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
build\Release\ledo_gdi_benchmark.exe > benchmark.csv
```

Comprobar manualmente: hover y cierre del tooltip al desactivar/mover la ventana; click/teclado y pulsación sostenida del UpDown, rango y EN_CHANGE; submenús por ratón y teclado, separadores, entradas deshabilitadas, scroll y retorno de foco; DPI 100/125/150/200 % y cruce entre monitores; tema claro/oscuro y contraste alto; lectura de nombres y navegación con Narrador. Comparar `benchmark.csv`, `selective-size.csv` y los handles GDI/USER del flujo CI. Medir working set, memoria privada y CPU en reposo de cada consumidor una vez integrado; el benchmark gráfico no sustituye esa medición. No afirmar una mejora porcentual hasta comparar mediciones equivalentes con v0.5.7.

## Historial v0.5.7 (referencia, sustituido por los cambios anteriores)


## Cambios de esta versión
- `popup`: menú de acciones GDI con selección, marcas, separadores, iconos opcionales por callback, teclado, desplazamiento compartido cuando no cabe. `history_menu` y `popup_dropdown` conservan su API. El menú del sistema permanece nativo. El popup necesita excepción de cierre por pérdida de foco (`is_action_popup`). Submenús y accesibilidad UI Automation aún no implementados.
- `tooltip`: ayuda no activable basada en `TrackMouseEvent(TME_HOVER | TME_LEAVE)` del encabezado, sin timer propio. Módulo separado de `popup`.
- `input`: `style_input`, `create_input`, `read_numeric_input`, `set_numeric_input`; EDIT nativo conserva teclado, selección, IME y portapapeles. Validación entera al confirmar, sin botones de incremento/decremento todavía. HEX/RGB del selector de color usan el estilo común.
- `DrawContext::toggle` centraliza el dibujo de switches, incluido el adaptador Predator. Rasterización compartida con casillas y fallback GDI; se retiró el pintor específico anterior.
- Auditoría estática rechaza creación de menús clásicos propios y tooltips clásicos; se permite el menú del sistema. Los controles y diálogos nativos externos no se modifican.
- Validación portable no compila ni ejecuta Win32. MSVC x64, pruebas de interacción, DPI multimonitor, accesibilidad y consumo pendientes. No se han migrado aplicaciones consumidoras.

## Historial y documentación anterior (puede describir comportamientos reemplazados)


- Módulo opcional `action_buttons`: 12 acciones (Accept, Cancel, Yes, No, Apply, Close, Save, Restore, Refresh, Import, Export, Delete). `action_spec`, `action_palette`, `action_content` y `action_width` definen etiqueta, función, colores y geometría. Aceptar/Sí/Aplicar comparten check, Cancelar/No/Cerrar comparten aspa de acción; la X del encabezado conserva su hover rojo independiente. Se reutilizan las rutas originales de PredatorNative y el Refresh del núcleo; la única geometría nueva es la papelera Eliminar. Se mantienen las coordenadas originales de 24 unidades y trazo lógico 2 (aprox. 1,33 px en un icono de 16 px, en lugar de forzar un trazo exacto de 1,6 px y alterar la geometría).
- Botones de 32 DIP de alto, ancho mínimo de 100 DIP cuando hay espacio, radio 8 DIP (diámetro GDI 16), icono 16 DIP, margen 10 DIP, separación icono/texto 6 DIP, separación entre botones 8 DIP y fuente Segoe UI 12 DIP. Se mide el texto para calcular anchuras, con elipsis si no cabe y alternativa de texto cuando el espacio es demasiado estrecho para icono y etiqueta.
- Paletas de cuatro estados: normal, hover, presionado, deshabilitado. El icono principal usa el acento del tema; Eliminar es rojo, con rojo más claro en tema oscuro para contraste. La X del botón Cancelar usa el color neutro de texto, no el color destructivo. La entrada, foco, teclado y notificaciones siguen a cargo del BUTTON Win32 de dibujo propio. El hover se gestiona con TrackMouseEvent/WM_MOUSELEAVE, sin temporizadores de aplicación, sin polling. Dibujos mediante el mismo GlyphCanvas GDI con supermuestreo 4x y superficies transitorias. No se añade un segundo rasterizador.
- `show_dialog` y `choose_color` ya usan el nuevo pintor. Los diálogos permiten personalizar explícitamente `accept_action` y `cancel_action` (por defecto Accept/Cancel). Los dos campos de etiqueta de DialogConfig pasan a ser nulos por defecto: un nulo obtiene la etiqueta de `action_spec`; una etiqueta no nula sobrescribe únicamente el texto. La confirmación conserva Cancelar como foco inicial y códigos de retorno existentes. Los demás widgets específicos anteriores conservan sus pintores visuales y geometrías compartidas; la migración de los consumidores no está incluida.
- Selección independiente: `-DLEDO_GDI_MODULES=action_buttons` y `-DLEDO_GDI_ACTION_GLYPHS="Accept;Cancel"`; por defecto ALL. Los módulos `dialog` y `color_picker` añaden `action_buttons` y requieren ambas acciones. El pintor de compatibilidad `paint_dialog_button` también requiere ahora `action_buttons`. No requiere catálogos Predator ni List habilitados. Las rutas de iconos no seleccionadas no se instancian en este pintor; no se garantiza tamaño del PE hasta medirlo en MSVC. `show_dialog` devuelve Failed si se solicita una acción no compilada.

```cpp
#include "LedoGDIDialog.hpp"
using namespace ledo_gdi;
DialogConfig cfg{L"Restaurar configuración", L"PredatorNative",
                 L"¿Recuperar los valores predeterminados?", DialogKind::Confirmation};
cfg.accept_action = Action::Restore;
if (show_dialog(main, cfg) == DialogResult::Accepted) { /* restaurar */ }
```

Para usar un botón de acción independiente, crear BUTTON con BS_OWNERDRAW y WS_TABSTOP, etiquetarlo con `action_spec(action).label` (o texto propio), llamar a `track_action_hover(hwnd)` y desde WM_DRAWITEM invocar `paint_action_button(item, theme, font, action)`. `measure_action_button` proporciona el ancho en píxeles. El host gestiona los eventos BN_CLICKED y el cambio de tema. No hay cambios a las apps consumidoras.

Validación local: 12/12 pruebas portables GCC Release y 12/12 Clang Debug con ASan/UBSan; verifican selección, geometría, estados, paletas, alias de iconos, anchos y DPI. Se incluye una prueba GDI de Windows y CI de compilación selectiva con solo Accept/Cancel. No se han compilado/ejecutado las rutas MSVC/Win32 en Linux. Pendientes: validación real de renderizado, foco/teclado, hover, DPI multimonitor del selector RC, accesibilidad y RAM/CPU. Sin nuevos hilos, DLL propias ni temporizadores permanentes. Recompilar consumidores cuando se migren.

---

# LedoGDIEngine v0.5.5 — temas y ventanas secundarias

## Novedades

- `LedoGDITheme.hpp`: modo claro/oscuro por árbol de ventanas propietarias (mismo hilo UI). `set_window_theme(main, dark)` publica un mensaje registrado `ledo_gdi_theme_changed()` a las ventanas de ese árbol. Las ventanas nuevas pueden consultar `inherited_dark(hwnd)`. No se usa polling, registro global de instancias, hilo ni temporizador. El primer encabezado de una raíz establece el tema inicial si no existe. El host procesa el evento para pintar su contenido, actualizar su `Theme` prestado a los switches y repintar listas, gráficos y otros controles de dibujo. Para ventanas propias arbitrarias, crear `WindowHeader` y atender el evento; no se interceptan ventanas del sistema ni otros procesos. `WindowHeader::set_dark` sigue siendo una operación local.
- El encabezado, selector redondeado y scrollbar reciben el evento. El scrollbar interno del selector utiliza la paleta del selector (no un segundo renderizador). Los `ScrollBar` pueden desactivar la herencia con el último parámetro `follow_theme=false`.
- Módulo opcional `dialog` (`window;scrollbar` como dependencias) con `show_dialog(owner, DialogConfig)` y resultados Accepted/Cancelled/Failed. Modal Win32 sin recurso RC adicional, marco DWM, encabezado de 44 DIP, botones GDI con entrada nativa, confirmación con Cancelar como foco inicial, desplazamiento de mensajes largos mediante el scrollbar común. No se añade otro ejecutable a las aplicaciones. El demo de ventana usa un diálogo de confirmación.
- Selector de color: incorpora encabezado común, paleta heredada, pinceles RAII, campos de entrada Win32 con colores temáticos y botones con dibujo común. Conserva recurso RC, validación y conversión HSV/RGB/HEX. El borde de edición sigue siendo nativo. `color_picker` selecciona ahora el módulo `window`.
- Los diálogos de archivos del sistema, menús Win32 de acciones y el OSD original mantienen su comportamiento. No hay llamadas al cuadro de mensajes clásico en el motor; el consumidor debe migrar sus propias llamadas al nuevo API. No se cambian las aplicaciones consumidoras ni se garantiza accesibilidad UI Automation completa para texto dibujado/scrollbar.

```cpp
#include "LedoGDITheme.hpp"
#include "LedoGDIDialog.hpp"
using namespace ledo_gdi;
// Después de crear main, en el hilo de interfaz:
set_window_theme(main, true);
// En WndProc: si msg == ledo_gdi_theme_changed(), refrescar la paleta del host
// con window_theme(wParam != 0) e invalidar su contenido.
auto answer = show_dialog(main, {L"Confirmación", L"PredatorNative",
    L"¿Restaurar la configuración?", DialogKind::Confirmation,
    L"Restaurar", L"Cancelar", nullptr, Action::Restore});
if (answer == DialogResult::Accepted) { /* aplicar cambios */ }
```

Compilación selectiva: `-DLEDO_GDI_MODULES=dialog;dropdown;color_picker` (entre comillas según el shell). El selector de color requiere enlazar su recurso con `ledo_gdi_enable_color_picker(target)` como antes. Las aplicaciones siguen siendo autónomas y usan enlace estático. Pruebas portables incluyen geometría de diálogos a siete DPI, límites de viewport y auditoría de código; pruebas Win32 añadidas para herencia, aislamiento de árboles, cambio de tema y respuestas modales. Compilación MSVC, renderizado, accesibilidad, gestión de foco, DPI/multimonitor y RAM/CPU requieren validación en Windows. No se ha compilado ni ejecutado el nuevo código Win32 en este entorno Linux.

---

# LedoGDIEngine 0.5.4 — Selector con barra de desplazamiento común
By Abel Elias Ledo Amachi. C++17 / Win32 AMD64, GDI. Base: 0.2.0. Rasterizador y gráficos históricos procedentes de PredatorNative 0.5.85. No se asigna una licencia nueva al código del usuario.

Conserva las doce áreas de la versión anterior y añade la extracción visual de PredatorNative v0.5.85. No se han ejecutado binarios Windows desde este entorno. La versión es candidata a validación, no release estable certificada. No se han modificado IGLNative, WUHideNative, NativeNV ni PredatorNative.

## Componentes

| Área | Código | Comportamiento |
|---|---|---|
| Repintado por regiones | `LedoGDIUI`, `LedoGDIControls`, `LedoGDIEngine` | `RectVisible`, `PaintScope`, invalidación de rectángulos separados y de dos HWND, clip GDI. El host llama a las funciones en sus eventos. |
| DIB reutilizable | `DibSurface` | Superficie por ventana/hilo, tamaño exacto; hasta 64 KiB de píxeles retenidos por workspace para iconos pequeños. |
| RAII | `LedoGDIResources`, `DcState`, `DibSurface` | DC/bitmap, selección/estado, fuentes/plumas propias, Begin/EndPaint y menú. No se adoptan objetos stock. |
| Caché | `IconWorkspace` | Opcional, ocho máscaras de hasta 32x32 (8192 bytes más metadatos), FIFO; geometría y tamaño, independiente del color. Supermuestreo 4x. Iconos grandes siguen usando superficie transitoria. |
| Interruptor | `create_toggle`, `style_toggle` | Checkbox nativo con dibujo GDI opcional; `BM_GETCHECK`, `BN_CLICKED`, foco y teclado. |
| Deslizador | `create_slider`, `paint_slider` | Trackbar nativo, valor y rango de 32 bits; eventos WM_HSCROLL. El dibujo opcional usa geometría del control. |
| Layout | `stack_layout`, `apply_layout` | Filas/columnas de tamaños fijos y ponderados, DPI, sin asignación dinámica; mueve solo HWND cuya geometría cambia. |
| Menús | `create_dropdown`, `popup_dropdown` | Selector propio redondeado de PredatorNative con scrollbar común; menú emergente nativo de acciones. |
| Teclado | `route_keyboard` | IsDialogMessage; Tab/Shift+Tab, foco y acciones nativas; el host mantiene WS_TABSTOP. |
| Gráficos históricos | `LedoGDIHistory`, `LedoGDIChart` | Ring de 3602 muestras por canal, tres canales, intervalos 30s–1h, preserva primero/último/extremos por píxel, discontinuidades y rejilla adaptable. |
| Tema | `light_theme`, `dark_theme` | Paletas para dibujo propio. Selector redondeado y popup con paleta propia; menús de acciones conservan el tema del sistema. No fuerza modo oscuro global. |
| Medición | `ledo_gdi_benchmark` | CSV de tiempo pared/CPU, memoria privada/working set y objetos GDI/USER, DPI 96/144/192; caché y regiones. |

## Principios y límites

- Biblioteca estática, sin procesos, timers, threads, polling ni servicios propios. GDI/User32, Common Controls del sistema para controles interactivos. Sin GDI+, Direct2D, DirectWrite, WebView2 ni frameworks de terceros.
- `DrawContext` y `ToggleStyle` toman prestados tema, fuente y HDC. Tema/estilo deben vivir hasta destruir o desasociar el HWND; no compartir workspace entre hilos. HDC con coordenadas en píxeles y modo MM_TEXT. `GdiOwner` solo para handles propios y no seleccionados al destruir; `DcState` restaura selección antes de liberar.
- El cache ocupa 8 KiB de máscaras más metadatos; DIB de hasta 64 KiB, combinador de hasta 4 KiB en pila. `release_scratch()` libera DIB sin perder máscaras; `clear()` invalida todo. No es una medición de RAM del proceso. Cache no se activa por defecto para consumidores existentes.
- Historial conserva semántica de PredatorNative: valor cero indica ausencia de medición, valores 1..65535, tiempo monótono en ms. Máximo 3602 muestras por canal, 6 bytes/muestra más metadatos (unos 63.3 KiB para tres canales). El host debe muestrear, elegir ventana temporal y solicitar repintado; no se crea muestreo automático.
- Tema oscuro de controles nativos, accesibilidad UI Automation/lectores de pantalla, interacción real con teclado y escalas DPI deben verificarse en Windows. El estilo del switch se apoya en la semántica de checkbox nativo y no pretende sustituir toda la infraestructura accesible de Windows. No se asegura compatibilidad con todos los temas de alto contraste.
- La interfaz de dibujo se conserva en general a nivel fuente; para selectores creados manualmente ver migración 0.5.4. Recompilar consumidores. No se cambia hardware ni se agrega lógica de GPU.

## Integración

```cpp
#include <LedoGDIControls.hpp>
#include <LedoGDIChart.hpp>
// Miembros de ventana: Theme theme; IconWorkspace icons; ToggleStyle style{&theme, nullptr};
// WM_CREATE: create_toggle(parent,id,L"Activado",false); style_toggle(hwnd,style);
// WM_COMMAND / BN_CLICKED: toggle_value(hwnd).
// WM_HSCROLL: slider_value(hwnd); WM_NOTIFY/NM_CUSTOMDRAW: paint_slider(...,theme).
// Antes de TranslateMessage/DispatchMessage: route_keyboard(parent,msg).
// WM_PAINT: PaintScope paint(parent); DrawContext c(paint.dc(),dpi,theme,&icons);
```

`examples/demo.cpp` muestra todos los controles interactivos, layout adaptable, dos temas e histórico de ejemplo **sintético**, sin muestreo de sensores. Los ejecutables de demo, benchmark y pruebas son exclusivamente de desarrollo y se construyen solo con la opción de pruebas. El consumidor final sigue siendo un solo EXE.

## Compilación y pruebas

```bat
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DLEDO_GDI_TESTS=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
build\Release\ledo_gdi_demo.exe
build\Release\ledo_gdi_benchmark.exe > benchmark.csv
```

Pruebas Windows incluidas: recursos GDI, igualdad de píxeles con/sin caché, recorte, controles, notificaciones, layout y estabilidad de GDI al dibujar históricos. GitHub Actions configurado para compilar y ejecutarlas. El benchmark sintético no mide RAM en reposo de una aplicación ni garantiza que el cache sea más eficiente; comparar ejecuciones repetidas, y medir por separado la app real. No se han ejecutado MSVC, Actions, ni pruebas visuales aquí.

Pruebas portables realizadas en Linux:

```sh
cmake -S . -B build-portable -DLEDO_GDI_PORTABLE_TESTS_ONLY=ON
cmake --build build-portable
ctest --test-dir build-portable --output-on-failure
```

GCC Release con -Wall -Wextra -Wpedantic: 2/2 suites aprobadas. Clang Debug con ASan/UBSan: 2/2 suites aprobadas. Prueban escalado, límites, geometría, distribución, estados, ring, orden de muestras, discontinuidades y reducción a columnas de píxeles. No sustituyen pruebas nativas Windows.

## v0.3.0 — catálogo y controles PredatorNative

Fuente: `PredatorNative_v0.5.85_source(1).zip`, concretamente `apps/PredatorSettings/dark_ui.hpp`, `profile_geometry.hpp`, `history_graph.hpp`, `main.cpp`, `hotkeys_panel.hpp`, `hotkeys_host.cpp`, `thermal_panel.hpp`, `thermal_model.hpp`, `apps/common/color_picker*`, `smooth_controls.hpp`, `rounded_checkbox.hpp` y la plantilla de diálogo de `app.rc`.

- `LedoGDIPredator.hpp`: 56 entradas adicionales (5 módulos, 4 refrigeración, 3 dispositivos RGB, 4 etiquetas RGB, 3 potencia, 11 acciones, 5 perfiles, 13 estados OSD, 8 auxiliares). Algunas comparten geometría, por ejemplo los perfiles OSD. Se conservan los seis `Glyph` anteriores. `draw_predator()` usa las geometrías originales y el rasterizador 4x de LedoGDIEngine; no consume caché nueva permanente. La caché previa continúa para los seis iconos base. Los iconos compuestos se dibujan en pasadas sucesivas como en PredatorNative.
- `LedoGDIPredatorStyle.hpp`: estilo claro original optativo, para botones de acción, ComboBox de solo selección con owner-draw, trackbar, pestañas, divisor, texto, campos de texto y checkbox. Llamar `style_for` al crear controles, `attach` después, `draw_combo_item` desde el WM_DRAWITEM del padre. La clase estándar Win32 sigue gestionando eventos. No usar al mismo tiempo dos subclases visuales distintas sobre un mismo control. El tema oscuro de LedoGDIEngine 0.2.0 se conserva; este port del estilo Predator es claro, no se ha convertido cada control original a tema oscuro.
- `LedoGDIPredator.cpp`: iconos, botones de cierre y reloj, muestra de color, previsualización esquemática de teclado en cuatro zonas, tapa y botón de modo; tarjetas de navegación/perfil, superficie OSD, bitmap de menú. Las funciones de dibujo reciben datos del consumidor. `create_menu_bitmap` devuelve un HBITMAP propio que debe destruirse con DeleteObject después de destruir el menú. `history_menu` devuelve la selección sin guardar preferencias ni cerrar ventanas. Menús emergentes Win32 conservan apariencia y navegación del sistema; no es un sistema de menús dibujado desde cero.
- `LedoGDIColorPicker.hpp`: selector HSV/RGB/HEX con 20 colores predefinidos, teclado, ratón y validación del original. Ahora es un diálogo modal independiente del hardware, devuelve `std::optional<LedColor>`, sin estado global. Los buffers originales ocupan 231840 bytes de píxeles, más estado, únicamente mientras está abierto. En CMake del consumidor habilitar RC (`project(... LANGUAGES CXX RC)` o `enable_language(RC)` en el directorio superior) y llamar `ledo_gdi_enable_color_picker(mi_exe)` tras añadir la biblioteca. Alternativamente añadir `resources/LedoGDIColorPicker.rc` como fuente del ejecutable. No necesita DLL propia. Si no se llama al selector, no se reserva su búfer.
- `LedoGDICurveModel.hpp` y `LedoGDICurve.hpp`: curvas térmicas CPU/GPU de 30–100°C y 0–100%, selección de puntos, add/move/remove, hit test y marcadores de lecturas aceptadas o previstas. Es un port visual con almacenamiento fijo y funciones genéricas de edición: el consumidor debe conectar eventos de ratón/teclado y aportar las lecturas; no ejecuta control térmico ni interpola comandos de ventilador. Se conserva el histórico anterior.
- `ledo_gdi_catalog.exe`: demostración de desarrollo con todo el catálogo, tema del canvas y selector de color. No es un segundo ejecutable de las aplicaciones finales. `ledo_gdi_catalog_tests` valida dibujo visible de cada entrada a 16/24/48/92 px y objetos GDI; todavía no ejecutado en Windows.

Ejemplo:
```cpp
#include <LedoGDIPredator.hpp>
#include <LedoGDIColorPicker.hpp>
// En WM_PAINT (coordenadas de píxel):
// draw_predator(dc, 48, 48, 32, PredatorGlyph::ProfileTurbo, ink, paper);
// auto color = choose_color(hwnd, {255, 128, 0});
```

No se trasladan los procesos residentes, IPC, adquisición de sensores, persistencia, comandos de GPU/RGB, perfiles hardware, automatización ni layouts específicos de páginas completas de PredatorNative. El OSD es su dibujo, no una ventana temporal propia del motor. Los controles visuales se pueden reutilizar por separado; la integración de páginas completas y su comportamiento queda en cada consumidor. No se modifica el código de PredatorNative ni de las aplicaciones existentes en este ZIP.

Pruebas de esta versión: GCC Release 4/4 suites; Clang Debug ASan/UBSan 4/4 suites; revisión automática de 56 entradas del catálogo y su dispatcher; ZIP completo/diferencial verificados. Sin compilación MSVC, inspección visual Windows, pruebas GDI o benchmark real. El port no implica reducción demostrada de RAM/CPU.

## v0.4.0 — componentes de WUHideNative

Origen: `WUHideNative-v0.0.4.zip`, `src/ui/icons.cpp`, `src/ui/icons.h` y `src/ui/window.cpp`, de Abel Elias Ledo Amachi. Se portan las 17 geometrías y se reutiliza el rasterizador existente (no se incluye la clase GlyphCanvas duplicada de WUHideNative). Hay 79 entradas de catálogo: 6 base, 56 Predator, 17 WUHide; algunas son variantes o comparten geometría. `CircleCheck` conserva su marca blanca mediante una segunda cobertura, sin introducir máscaras adicionales en el caché monocromático. Las 17 entradas se dibujan de forma transitoria.

- `LedoGDIList.hpp`: `ListGlyph`, `draw_list_glyph`, paleta clara/oscura de WUHide, botones de acción y contadores, encabezado con selección triple, fila con textos y estado de visibilidad, secciones de detalle de columnas configurables y barra de desplazamiento. Reciben HDC, fuente, rectángulos y datos prestados del consumidor; no consultan Windows Update.
- `LedoGDIListModel.hpp`: `ListMetrics` almacena desplazamientos acumulados (4 bytes por fila + centinela, sin contar vector y capacidad); `visible`, `hit`, `reveal`, `thumb` y `scroll_from_thumb`. Recalcular alturas únicamente al cambiar datos, ancho, fuente, DPI o expansión; buscar el rango visible en O(log n) y pintar solo esas filas. `ListSelection` ofrece selección individual, total/parcial, contador y expansión exclusiva. El consumidor conserva el orden de filas, eventos y accesibilidad. No es un HWND de lista autónomo: enlazar entrada del ratón/teclado y pintar los detalles elegidos. No se porta la lógica WUA, limpieza de caché, operaciones sobre el sistema ni el hilo de trabajo. Tampoco se copia el icono de aplicación `.ico` de WUHide.
- Catálogo de desarrollo ampliado con las 79 entradas, y pruebas de geometría, interacción del modelo y pintura GDI. No se crean hilos, servicios, temporizadores ni DLL propias. Las aplicaciones existentes no se modifican.

Ejemplo de integración:
```cpp
#include <LedoGDIList.hpp>
// Calcular una vez las alturas (measure_list_row y detail_section con paint=false).
// metrics.rebuild(extents.data(), extents.size());
// auto span = metrics.visible(scroll, viewport_height);
// WM_PAINT: recorrer [span.first, span.end), usar metrics.top(i)-scroll;
// llamar paint_list_row y detail_section con paint=true en las filas visibles.
// WM_LBUTTONDOWN: resolver índice con metrics.hit(y+scroll), distinguir
// selección y expansión; actualizar ListSelection, recalcular si cambia altura.
// Pintar barra con metrics.thumb(scroll, viewport_height, scale(24,dpi)).
```

El modelo es independiente del sistema operativo. No se ha medido aún el rendimiento efectivo de Windows, ni comprobado las nuevas funciones GDI con MSVC. Los nuevos módulos son optativos y no reservan memoria si no se utilizan. Las pruebas nativas se ejecutarán con la configuración de CI ya incluida.


## v0.5.0 — selección estática, EliteHotkeys y AJ159APEXControl

Base: v0.4.0. Fuentes del usuario: EliteHotkeys v0.2.40 y AJ159APEXControl v0.1.18; posición del OSD recuperada de PredatorNative v0.5.85 (`hotkeys_host.cpp`, `osd_protocol.hpp`). No se incorporan operaciones HID/WMI/Fn ni lógica de hardware. No se asigna una nueva licencia.

- Biblioteca STATIC. Selección de unidades de compilación mediante `LEDO_GDI_MODULES` (ALL, NONE o lista separada por punto y coma). Core y UI siempre disponibles. Los catálogos base, Predator y lista admiten selección de entradas por nombre con `LEDO_GDI_BASIC_GLYPHS`, `LEDO_GDI_PREDATOR_GLYPHS`, `LEDO_GDI_LIST_GLYPHS`. Las enumeraciones conservan sus identificadores; las funciones de dibujo omiten las entradas deshabilitadas. Los módulos compuestos `predator_widgets` y `list_widgets` requieren sus catálogos completos; las funciones auxiliares que agrupan geometrías pueden conservar código común. No se garantiza reducción de tamaño hasta medir el PE y mapa de enlazado. `/Gy /Gw /O2 /OPT:REF /OPT:ICF` y `/GL /LTCG` opcionales en Release; CI incluye un consumidor mínimo para comparar tamaño y verificar selección.
- `fonts`, `options`, `panel`: fuentes nativas con RAII, esquinas DWM, datos numéricos de ComboBox independientes de su etiqueta, paneles que conservan HWND y estado al ocultar/mostrar y tamaño de ventana limitado al área de trabajo. La navegación nativa se conserva con `route_keyboard` previo. Los helpers no crean procesos ni hilos.
- `toast`: ventana OSD transitoria inspirada en EliteHotkeys. Posición por defecto de PredatorNative: centro horizontal del monitor principal, margen superior 2% de la altura; si el consumidor indica HWND se elige su monitor. Tamaño del OSD de icono 156x156 unidades a 96 DPI, dibujo original de 92x92 si se utiliza `draw_osd_surface`; texto 240x48 unidades. Duración predeterminada 1000 ms, configurable. Fondo oscuro, opacidad 245/255, región redondeada de 14 unidades, sin activación y transparente a entrada del ratón. Reutiliza HWND mientras está visible; el timer de expiración existe solo mientras se muestra. Al cerrar se destruye la ventana. El consumidor controla su ciclo de vida en el hilo GUI. No se instala ni inicia ningún proceso residente. Para OSD de iconos con geometrías Predator añadir `predator_widgets` o proporcionar un callback de dibujo propio.
- `tray`: helper de Shell_NotifyIcon, notificaciones y recuperación por `TaskbarCreated`. El host reenvía el mensaje, conserva HICON prestado y decide si usa bandeja. No sondeo.

Ejemplo de selección CMake para una aplicación mínima (antes de `add_subdirectory`):

```cmake
set(LEDO_GDI_MODULES "toast;fonts" CACHE STRING "" FORCE)
set(LEDO_GDI_BASIC_GLYPHS "System;Refresh" CACHE STRING "" FORCE)
set(LEDO_GDI_PREDATOR_GLYPHS "NONE" CACHE STRING "" FORCE)
set(LEDO_GDI_LIST_GLYPHS "NONE" CACHE STRING "" FORCE)
add_subdirectory(libs/LedoGDIEngine)
target_link_libraries(mi_exe PRIVATE LedoGDIEngine)
```

OSD (instancia propiedad de la aplicación, en su hilo GUI):
```cpp
#include <LedoGDIToast.hpp>
// ledo_gdi::TextToast osd;
// osd.show(nullptr, L"Configuración aplicada");
// Con predator_widgets: osd.show_icon(nullptr, L"Eco", ledo_gdi::draw_osd_surface, 4);
```

Validación local: pruebas portables de posición, geometría, modelos y selección de catálogo; no se ha compilado MSVC ni ejecutado CI o medido RAM/CPU. Los temporizadores que se mencionan en versiones previas como inexistentes se refieren al motor de dibujo; el módulo opcional de OSD introduce exclusivamente un timer temporal de cierre. No se modifica ninguna aplicación consumidora.

## v0.5.1 — selector único
- `LedoGDIDropdown.hpp` concentra el dibujo y el estilo del ComboBox de selección. `create_dropdown` usa por defecto el estilo claro de PredatorNative: diámetro 22 DIP, selección 25 DIP, filas 26 DIP, borde y flecha originales. `predator_style::attach` delega en el mismo componente.
- Usar `create_dropdown(..., theme)` o `set_dropdown_theme(hwnd, theme)` para tema oscuro/personalizado. La paleta se copia por control, se libera en `WM_NCDESTROY` y no requiere un hilo ni temporizador. La lista se dibuja por `WM_DRAWITEM` en un subclass del padre; las notificaciones `CBN_*` siguen siendo nativas.
- La lista, su marco y scrollbar siguen siendo ventanas nativas; no se promete popup exterior redondeado ni oscuro integral. Los menús de acciones (`popup_dropdown`) y filas expandibles siguen siendo componentes distintos.
- Pruebas Windows añadidas: estilos, selección, tema, dibujo de filas, etiquetas largas y estabilidad de objetos GDI. Requieren MSVC/Windows; no ejecutadas en Linux.
- No se han migrado aplicaciones existentes.

## v0.5.2 — Encabezado de 44 DIP

Módulo estático opcional `window` (`LedoGDIWindow.hpp/.cpp`). No modifica las aplicaciones existentes. Integra diseño de dos filas de WUHideNative con marco y estados del botón X de PredatorNative. A 96 DPI: altura 44 px, icono 32×32, botones 34×32, radio 8, separación 4, margen vertical 6, título Segoe UI 13 y créditos 11. X de aproximadamente 12.8 px y trazo de 1.6 px. Escalado lógico 44/55/66/77/88 px a 100/125/150/175/200%.

- `WindowHeader` crea una ventana hija con `BUTTON` owner-draw nativos: teclado, foco, notificación BN_CLICKED, nombre accesible y tooltip de Common Controls. `HeaderButton` permite icono, texto o ambos, acciones propias o minimizar/maximizar/restaurar/cerrar. El host proporciona el icono principal y callbacks que reutilizan las familias vectoriales seleccionadas. No se incluye una familia de iconos adicional.
- Se pueden definir hasta 12 botones; `Close`, si se solicita, va al final. El layout reserva título e icono, y oculta acciones de izquierda a derecha cuando falta anchura, manteniendo el cierre hasta que ni siquiera quepa. Los ocultos no tienen tabulación. El host debe escoger un ancho mínimo razonable o proveer otros accesos a las acciones ocultas.
- `set_dark` cambia la paleta del encabezado, no el tema global. `set_enabled`, `invalidate_button` permiten cambios individuales. El hover invalida exclusivamente el botón anterior y el nuevo; no hay polling, timer propio del encabezado ni hilos. Los tooltips nativos tienen su temporización gestionada por Windows. El DIB de iconos de sistema es perezoso y se libera al destruir el encabezado o cambiar DPI. La memoria se debe medir en Windows.
- `window_frame_message` es integración **opcional** para un HWND superior con estilo estándar de sistema (por ejemplo `WS_OVERLAPPEDWINDOW`); intercepta `WM_NCCALCSIZE` y `WM_NCHITTEST` y mantiene una zona de resize de 5 DIP, y usa el área de trabajo del monitor al maximizar. `apply_window_frame` solicita esquinas DWM y modo de borde oscuro. El fondo de encabezado y las acciones son GDI. No se emula Snap Layouts ni se garantiza integración con auto-ocultación de barra de tareas, accesibilidad completa o modos de alto contraste; validar comportamiento del marco, multimonitor, arrastre y maximización en Windows.
- `HeaderConfig` y `HeaderButton` toman prestados título, créditos, etiquetas, HICON y contextos; deben vivir hasta que se destruya el encabezado. Se copian las definiciones de botón, no las cadenas ni los recursos del host. Instancia C++ en el hilo GUI, debe sobrevivir al HWND. El consumidor debe invocar `place` desde WM_SIZE/WM_DPICHANGED, aplicar el rectángulo sugerido por Windows y ajustar contenido bajo `header.height()`. Si usa `IsDialogMessage` conserva Tab/Shift+Tab.
- Demo: `ledo_gdi_window_demo.exe` (solo con TESTS=ON), contiene iconos de WUHideNative y reloj/menú de PredatorNative, cambio de tema, refresco de ejemplo, minimizar/maximizar y cerrar. No actúa sobre hardware. La elección de intervalo y cierre al perder foco son datos de ejemplo, no un sensor ni una política de cierre real.

Compilación selectiva independiente del catálogo:

```bat
cmake -S . -B window-only -G "Visual Studio 17 2022" -A x64 -DLEDO_GDI_MODULES=window -DLEDO_GDI_BASIC_GLYPHS=NONE -DLEDO_GDI_PREDATOR_GLYPHS=NONE -DLEDO_GDI_LIST_GLYPHS=NONE -DLEDO_GDI_WINDOW_SMOKE=ON
cmake --build window-only --config Release
ctest --test-dir window-only -C Release --output-on-failure
```

Ejemplo mínimo de integración (ver `examples/window_demo.cpp` para WndProc completa):

```cpp
#include <LedoGDIWindow.hpp>
using namespace ledo_gdi;
// Miembro del estado de ventana (no una variable local de WM_CREATE).
WindowHeader header;
// WM_CREATE:
HeaderButton buttons[] = {{0, L"Cerrar", HeaderCommand::Close}};
header.create(hwnd, {L"MiAplicacion v1.0 x64", L"By Abel Elias Ledo Amachi",
                     nullptr, false, buttons, 1});
// WM_SIZE / WM_DPICHANGED: GetClientRect; header.place(rc.right, GetDpiForWindow(hwnd));
// WM_COMMAND: acciones propias (ID y BN_CLICKED). El cierre usa WM_SYSCOMMAND.
```

Pruebas locales: geometría de encabezado a 7 escalas DPI y anchos de 0 a 2397 px, cierre prioritario, alineación, hit-test y preservación de los modelos anteriores. Las pruebas Win32 (incluido el módulo aislado, interacción y recursos GDI) están incluidas en CI, pero no se han ejecutado aquí.


## v0.5.3 — Barra de desplazamiento universal

- Módulo opcional `scrollbar`: `LedoGDIScrollBar.hpp/.cpp`, modelo portable `LedoGDIScrollModel.hpp`. GDI/Win32, enlace estático; sin bitmap de respaldo, hilos, servicios, temporizadores ni animaciones. Un HWND hijo por barra interactiva, propiedad de la instancia C++ (hilo GUI; la instancia debe sobrevivir al HWND).
- A 96 DPI: pista e indicador de 6 px de grosor, 10 px en hover/arrastre, área de interacción de 14 px, extremos redondeados (radio normal 3 px), indicador mínimo de 24 px cuando hay recorrido suficiente. Escalado con `scale`; para pistas muy cortas se reduce el mínimo para permitir recorrido. Tema heredado de `Theme`; colores se calculan a partir de su paleta.
- Orientaciones vertical y horizontal. Arrastre con captura del ratón, clic en pista para avanzar/retroceder una página (sin autorrepetición al mantener pulsado), rueda vertical/horizontal con acumulación de deltas parciales y preferencias de Windows, flechas, Inicio/Fin, Re Pág/Av Pág. Tabulación con `IsDialogMessageW`. Si el contenido cabe, la barra se oculta; el host redistribuye el contenido y reserva los 14 DIP solo si hacen falta. No hay efecto de ocultamiento por tiempo.
- `set_range(content, viewport, line)` y `set_position()` devuelven la posición ajustada y no emiten eventos. Unidades físicas en píxeles, rango hasta INT_MAX. `place(x,y,length,dpi)` se llama al cambiar el tamaño o DPI. El host usa `LEDO_GDI_SCROLL_CHANGED` en `WM_NOTIFY` (`ScrollNotification`) y repinta únicamente su área de contenido. El control invalida únicamente su HWND al cambiar el estado visual. La barra **no** desplaza automáticamente controles hijos ni datos: la aplicación decide cómo dibujar y desplazar sus contenidos. Para recibir rueda sobre el contenido, reenviar sus mensajes a `wheel(delta, horizontal_message)`; por defecto usa el signo de rueda vertical. No hace polling ni instala hooks.
- `ListMetrics` conserva su API y usa las mismas fórmulas de `ScrollModel`. `paint_list_scrollbar` delega en el nuevo pintor y acepta DPI y hover opcionales; `list_widgets` activa `scrollbar` automáticamente. Las listas existentes de las aplicaciones todavía deben migrar sus eventos y coordenadas. El marco y la barra del popup ComboBox Win32 siguen siendo nativos: no se sustituyen por este control ni se altera su teclado.
- `paint_scrollbar` también puede usarse sin HWND en el dibujo de listas, con `scroll_geometry` para el hit-test y `ScrollModel` para la interacción. Los controles dibujados a mano no implementan todavía proveedor UI Automation/MSAA especializado; verificar accesibilidad y contraste en Windows.
- `ledo_gdi_scrollbar_demo.exe`: ejemplo de desarrollo con una cuadrícula de datos ficticios de 50 filas y 6 columnas, dos barras y cambio de tema. El contenido solo dibuja celdas visibles, la rueda con Shift desplaza horizontalmente. No modifica aplicaciones existentes.

Ejemplo de integración (miembro de estado del host):

```cpp
#include <LedoGDIScrollBar.hpp>
using namespace ledo_gdi;
ScrollBar vertical;
// WM_CREATE: vertical.create(hwnd, 100, Axis::Vertical, light_theme());
// WM_SIZE: vertical.place(x, y, viewport, dpi);
//          offset = vertical.set_range(contentHeight, viewport, scale(32,dpi));
// WM_NOTIFY: n = reinterpret_cast<ScrollNotification*>(lParam);
//   si n->hdr.code == LEDO_GDI_SCROLL_CHANGED e idFrom == 100:
//     offset = n->position; InvalidateRect(hwnd, &contentRect, FALSE);
// WM_MOUSEWHEEL: vertical.wheel(GET_WHEEL_DELTA_WPARAM(wParam));
```

Compilación de prueba aislada, sin catálogos de iconos:

```bat
cmake -S . -B scroll-only -G "Visual Studio 17 2022" -A x64 -DLEDO_GDI_MODULES=scrollbar -DLEDO_GDI_BASIC_GLYPHS=NONE -DLEDO_GDI_PREDATOR_GLYPHS=NONE -DLEDO_GDI_LIST_GLYPHS=NONE -DLEDO_GDI_SCROLLBAR_SMOKE=ON
cmake --build scroll-only --config Release
ctest --test-dir scroll-only -C Release --output-on-failure
```

Pruebas portables: geometría en siete DPI, ambas orientaciones, límites y saturación, rueda fraccionaria, cambios de rango, indicador mínimo y extremos de arrastre. Las pruebas Win32 de interacción, notificaciones, recursos GDI y compilación selectiva están configuradas en CI; no ejecutadas aquí. No se dispone de medidas reales de consumo en Windows.


## v0.5.4 — Eliminación de la barra clásica del selector

- Módulo estático opcional `dropdown` (nuevo `LedoGDIDropdown.cpp`), activa `scrollbar`. `controls` y `predator_widgets` incluyen `dropdown` como dependencia; no se agrega a consumidores que no usan estos módulos. El selector redondeado es ahora una clase HWND propia, con una ventana emergente GDI que se crea únicamente al abrirla. No crea un control ComboBox/ListBox del sistema ni usa sus barras de desplazamiento. No hay fallback visual a una barra clásica.
- Se conserva el campo de PredatorNative: radio visual (diámetro GDI de 22 DIP), flecha, borde y paletas. Hasta ocho filas de 26 DIP según espacio en el monitor; el popup abre arriba o abajo y se ajusta al área de trabajo. Solo pinta filas visibles. Si hay más filas, crea un `ScrollBar` vertical compartido (6/10 DIP, interacción 14 DIP, mínimo 24 DIP). La barra usa unidades de fila; no necesita bitmap nuevo. Si todas caben no crea el HWND de scrollbar.
- Selección por ratón, flechas, Inicio/Fin, Re Pág/Av Pág, Enter/Espacio, Escape/F4, Alt+flecha, Tab y búsqueda por carácter. La barra maneja arrastre, página y rueda de alta resolución con sus propias reglas; el popup conserva foco al usarla. Cierre al seleccionar, cancelar o desactivar. Sin nuevos timers ni hilos.
- `create_dropdown` conserva su API. `create_rounded_dropdown(parent,id,theme,style)` permite crear el selector vacío y usar `add_option`/`select_option`/`selected_option`. Se conserva un subconjunto explícito de mensajes `CB_*`: altas/inserción/borrado/reset, cantidad, selección, datos de ítem, texto, búsqueda, altura, estado y apertura/cierre. `CBS_SORT` opcional. Se emiten `CBN_DROPDOWN`, `CBN_SELCHANGE`, `CBN_SELENDOK`/`CBN_SELENDCANCEL`, `CBN_CLOSEUP` para interacción; cambios programáticos de selección son silenciosos. No se permite modificar estructuralmente la lista mientras está abierta: cerrar primero. No es un reemplazo binario completo de la clase ComboBox; no implementa edición, IME, búsqueda incremental multicaracter, todos los mensajes CB_*, ni UI Automation/MSAA.
- **Migración**: donde se creaba `ComboBox` directamente y luego se aplicaba `predator_style::attach`, sustituir la creación por `create_rounded_dropdown`. `style_rounded_dropdown` solo acepta la nueva clase. El padre ya no necesita `WM_DRAWITEM` para este control. `apply_layout` limita la altura cerrada a 27 DIP. Si el host posiciona directamente el HWND, usar 27 DIP y no la antigua altura del popup. No se cambian menús Win32 de acciones (`TrackPopupMenu`), cuadros de diálogo del sistema, campos de texto nativos ni los eventos WM_HSCROLL de trackbars (no son barras de desplazamiento de contenido).
- **Política de foco**: el popup es una ventana superior propiedad del host y recibe foco mientras está abierto. Para PredatorNative u otros hosts que cierran al perder foco, excluir su popup propio de dicha política; `is_dropdown_popup(hwnd)` permite detectarlo y verificar su dueño con `GetWindow(hwnd,GW_OWNER)`. Validar cierre, tabulación, movimiento entre monitores y DPI real antes de migrar. No se han modificado aplicaciones consumidoras.
- Pruebas portables: 10 suites; prueba nueva de geometría y ajuste de selección visible a siete DPI. Prueba Windows añadida (`ledo_gdi_dropdown_tests`) verifica existencia de barra propia con 30 opciones, ausencia con una, notificaciones y navegación; pendiente de ejecución MSVC. No hay medidas reales de rendimiento ni garantía de accesibilidad completa.
