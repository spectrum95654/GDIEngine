> Documento histórico: identificadores actualizados a la nomenclatura v0.8.0; los resultados y fechas corresponden a su versión original.

# LedoGDIEngine v0.7.0 — implementación de controles

By Abel Elias Ledo Amachi. Base v0.6.1. C++17, Win32 x64, GDI + GlyphCanvas, estático. Versión candidata, no estable.

## Alcance de los 12 puntos aprobados

| Punto | Código incorporado | Alcance / pendientes |
|---|---|---|
| 1. Pestañas | `create_tabs` propio, dibujo GDI, selección, foco, hover, teclado y notificaciones TCN | Compatibilidad TCM parcial: Unicode texto/param, selección, geometría, inserción/borrado, adjust. Sin imágenes, tooltips ni filas múltiples TCM. `create_native_tabs` conserva comportamiento anterior. |
| 2. Selector múltiple | `create_multi_dropdown`, consulta/cambio de selección y menú con casillas que permanece abierto | Cambios se confirman al cerrar incluso por Escape; notifica CBN_SELCHANGE una vez. Hasta 4096 opciones. |
| 3. Cascadas | `popup_cascade` / `popup_context_cascade` reutilizan pintor de menú, panel lateral, hasta ocho niveles | Apertura por clic o flecha derecha, sin hover automático ni temporizador. Menú antiguo sigue disponible. Probar posicionamiento en pantallas pequeñas y DPI distintos. |
| 4. Expandibles | `bind_expandable_stack`, reflow en BN_CLICKED, WM_SIZE y DPI | Alturas lógicas suministradas por host. El host sigue siendo responsable del contenedor de scroll y de su rango. |
| 5. Árbol virtual | `grid_set_tree`, información de profundidad/expansión y callback de toggle | El host proporciona una vista plana indexada de nodos visibles y la actualiza al expandir. No se almacena ni replica su árbol; el grid consulta sólo filas pintadas. No incluye construcción automática del índice ni UIA. |
| 6. Separador | `create_splitter`, arrastre con captura, teclado, proporción, mínimos, orientaciones | Host pasa los límites al redimensionar su ventana (`layout_splitter`). |
| 7. Propiedades | `create_property_grid` y `grid_set_edit_spec`, tipos texto, punto fijo, booleano, selección y solo lectura | No añade control por propiedad; booleano alterna al editar; opciones mediante picker opcional (p. ej. `popup_choose_option`). No es un editor con switch/combobox persistente en cada fila. |
| 8. Selección múltiple | `RowSelection`, casillas, Ctrl/Shift/Ctrl+A, API por rangos | Ctrl+A usa un intervalo; selección dispersa requiere memoria proporcional a los intervalos. El foco y la selección son estados distintos. Índices corresponden al orden actual del host. |
| 9. Edición de celdas | `grid_set_editor`, `grid_begin_edit`, `grid_end_edit`, único EDIT temporal, F2/Enter/doble clic | Host valida y almacena; Esc, pérdida de foco, cambio de geometría o scroll cancelan. Enter acepta si callback devuelve true. Hasta 511 caracteres. |
| 10. Muestras | `series_pixels` y `series_chart` emiten primera/última/mínima/máxima por columna, preservan huecos | O(N) lectura para preservar extremos, hasta 4 puntos por píxel por tramo continuo. No se descartan muestras originales. |
| 11. Tema oscuro | Paleta heredada de nuevos controles, color EDIT temporal, texto de selección HC; cambio por eventos | Controles nativos heredados (ListView, Hotkey, etc.) y contraste alto no certificados íntegramente. No se afirma cobertura visual total. |
| 12. Estados | `control_colors`, métricas comunes, tema claro/oscuro, hover, presión, foco y deshabilitado en pintores incorporados | Migración de todos los pintores históricos aún parcial; se preservan estilos semánticos específicos de acciones y encabezados. |

## Uso

- `widgets`: pestañas, splitter y stack. `popup`: multi-dropdown y cascadas. `grid`: tabla, árbol y propiedades (depende de `scrollbar`); selección de opciones mediante función inyectada, no añade una dependencia estática de grid a popup. `chart`: reducción de muestras. No se crea módulo adicional, se conservan los 23.
- Todos los HWND y callbacks se manejan en el hilo UI. Los callbacks de datos/validación/metadata no pueden reentrar, destruir controles, lanzar excepciones ni bombear mensajes. El picker es síncrono y puede bombear mensajes; el host debe conservar sus datos, orden y etiquetas hasta que termine la edición.
- `grid_set_multiple(g,true)`; `grid_select_range(g,0,1000000,true)` (si hay suficientes filas), `grid_selected_count(g)`; `grid_select(g,-1)` limpia selección. `grid_set_rows` recorta rangos. Al reordenar datos el host debe gestionar identidad y selección (los índices son de la vista).
- `grid_set_editor(g,commit,1)` limita edición a segunda columna. `grid_set_edit_spec(g,metadata,popup_choose_option)` activa tipos; `Fixed` usa unidades enteras escaladas y 0–6 decimales; `Boolean` entrega `L"0"`/`L"1"`; `Choice` entrega etiqueta. El host define el modelo y la validación definitiva. No requiere WIC.
- `GridTreeInfo` da profundidad (0–64), indicador de rama y estado; `GridTreeToggle` actualiza índice visible y retorna cantidad o -1. El control no copia las filas.
- `create_tabs` tiene mensajes TCM Unicode de texto y parámetro, no es una sustitución binaria completa de TabControl. `create_native_tabs` para compatibilidad completa. `Theme` añade `selected_text`; recompilar todo código consumidor, no mezclar objetos estáticos de versiones anteriores.
- No hay procesos, servicios, polling ni temporizadores nuevos permanentes. Popup usa bucle de mensajes bloqueante existente durante su vida; el resto trabaja con mensajes Win32.

## Verificación

Ejecutado localmente en Linux GCC: Release 17/17, Debug UBSan 17/17. Nuevos tests del modelo: selección de un millón de filas, 5000 operaciones aleatorias contra modelo de referencia, geometría de pestañas, 60 000 muestras en 600 columnas conservando picos, huecos y extrema. La suite no compila ni ejecuta código Win32 en este entorno.

Pruebas Windows incorporadas en tests `grid`, `widgets`, `popup`, `theme` (ya forman parte de CMake y GitHub Actions): selección, editor y validación decimal, árbol, pestañas propias, splitter, layout, menús cascada y multiselección, colores. No se ejecutaron aquí. MSVC/SDK no disponible. Pendientes: compilación real Release/Debug, regresión visual, DPI, foco/teclado real, compatibilidad Windows 10/11, UI Automation, contraste alto integral, recursos/consumo/tiempos, y migración de los siete consumidores. El catálogo de desarrollo muestra nuevas pestañas, menú lateral, selector múltiple y selección en tabla; no es aún una demostración completa de todos los puntos. Sin garantía de ausencia de errores Win32.

## Exclusiones

Exportación PNG y WIC descartados explícitamente. No se modifica ninguna aplicación consumidora. No se incluyen binarios ni dependencias de imagen. Se mantienen las API previas salvo el cambio de comportamiento documentado de `create_tabs` y la recompilación por `Theme`.
