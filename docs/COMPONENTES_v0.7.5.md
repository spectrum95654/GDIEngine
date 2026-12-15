> Documento histórico: identificadores actualizados a la nomenclatura v0.8.0; los resultados y fechas corresponden a su versión original.

# LedoGDIEngine 0.7.5 — Componentes e iconos

Autor: Abel Elias Ledo Amachi. Base: 0.7.4; referencia gráfica PredatorNative-main (1).zip, v0.5.85. No se modifica PredatorNative. El nombre del motor permanece provisionalmente intacto.

## API y alcance

- `CardData`, `paint_card`: un pintor síncrono para tarjetas de selección, navegación, acción, información y expansión. Estado, iconos, textos, alineación y contenido son aportados por el consumidor. `contextual_icon` y `content` reciben contexto prestado; el callback de contenido permite reutilizar `paint_capacity` y `sparkline` sin dependencia forzada de chart. `layout_card_content` posiciona y muestra/oculta un panel hijo ya existente. Las tarjetas no crean HWND propios, no detectan clics ni mantienen estado de selección; conectar a botones existentes, al sistema de foco y a los eventos del host. El consumidor mantiene selección exclusiva/múltiple. La tarjeta de perfil activo de 0.7.4 se conserva.
- `set_tab_icon`, `set_tab_layout`: callback de icono opcional por pestaña, disposición vertical/horizontal, altura lógica 16..256. Solo pestañas propias de `create_tabs`.
- `create_curve_editor`, `get_curve_editor`, `set_curve_editor`: dos curvas de 30..100 °C, 0..100 %, almacenamiento fijo. Arrastrar, doble clic para insertar, clic derecho para eliminar, flechas y Supr; Escape/captura perdida revierten un arrastre. WM_COMMAND/LEDO_GDI_CURVE_CHANGED al confirmar cambio; aplicación controla persistencia. No hardware ni telemetría; los marcadores vivos del pintor existente requieren integración adicional si se desean en el editor nuevo. Las curvas no son de dominio arbitrario: conservan restricciones de PredatorNative.
- `TechnicalRow`, `paint_technical_panel`: pares etiqueta/valor, hasta 32 columnas, sin hijos por fila; los datos se leen de forma síncrona. El host controla el scroll y las dimensiones.
- `GridHeaderGroup`, `grid_set_header_groups`, `create_matrix_grid`: cabeceras agrupadas de dos niveles, tramos no solapados, hasta 32 columnas; el grupo no se ordena. Reutiliza editores temporales y validadores de grid. El modelo de parámetros, ordenamiento, persistencia y hardware pertenecen al host.
- `draw_profile_tile`, `draw_module_tile`: adaptadores existentes delegan al pintor universal con geometría original de tarjeta (9, icono hasta 40, centro y+23, texto y+45). El tema claro conserva colores base; los estados comunes pueden variar en casos de foco/deshabilitado. Contraste visual exacto requiere Windows.

## Catálogo

37 entradas BASIC (antes 6); 56 PREDATOR; 17 LIST; 12 ACTION. Total: 122 entradas, no necesariamente geometrías distintas. `Glyph::Monitor` / `Glyph::Ram` son alias de `System` / `Memory` (se aceptan los nombres equivalentes al seleccionar BASIC en CMake). Los 32 iconos solicitados y el editor de curvas se cubren con 31 entradas nuevas y dos alias. `CurveEditor` y `HistoryChart` reproducen trazados de `apps/PredatorSettings/thermal_panel.hpp`. Se comparte el contorno de archivo con Report/File/FileAdd y Trash con el pintor de acciones. Otros iconos históricos conservan su catálogo y estilo original; no se ha fusionado exhaustivamente toda la geometría de los cuatro catálogos. `glyph_name`, `glyph_category` y el catálogo por páginas organizan BASIC en siete categorías y mantienen páginas PredatorNative, listas y acciones semánticas. Cada entrada BASIC tiene su guarda `LEDO_GDI_BASIC_*`; la prueba CMake comprueba todas las selecciones individuales. El enlace binario efectivo (mapa MSVC) debe verificarse en Windows. `predator_widgets` añade dependencia de `widgets`; `curve` usa comctl32 para subclassing. 23 módulos, sin dependencias externas.

## Validación de los 18 puntos

| Puntos | Estado |
|---|---|
| 1, 6–10 | Pintor universal y composición/expansión incorporados; el host aún gestiona interacción y controles hijos. |
| 2 | Pestañas con iconos y altura configurable. |
| 3 | Editor interactivo incorporado; marcadores vivos no integrados, validación Win32 pendiente. |
| 4 | Panel técnico incorporado. |
| 5, 11 | Matriz y grupos de cabeceras incorporados. |
| 12 | Adaptadores de tarjetas migrados; otros pintores Predator aún específicos. |
| 13, 14 | Trazados originales e iconos propuestos incorporados; dos alias. |
| 15, 17 | Categorías BASIC y catálogo paginado; los catálogos anteriores mantienen identidad y orden. |
| 16 | Consolidación parcial de geometrías compartidas. |
| 18 | Selección CMake comprobada; mapa binario y pruebas GDI sin ejecutar. |

GCC Release y Debug con UBSan: 21/21 pruebas portables por configuración. La compilación MSVC, las nuevas pruebas de HWND/GDI, apariencia real y mediciones de consumo requieren Windows. No se garantiza ausencia de errores. No WIC, PNG, servicios ni polling nuevo. El paquete diferencial se aplica sobre 0.7.4.
