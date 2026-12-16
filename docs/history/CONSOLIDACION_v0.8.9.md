# Consolidación v0.8.9 — primera etapa

Base: v0.8.8. Los puntos 281–310 quedan en reserva, sin implementar. Los puntos 1–280 aprobados no se consideran cerrados en bloque.

## Cambios de esta entrega
- 250–253: slider simple conserva la API TBM, pero gestiona arrastre y notificación WM_HSCROLL sin pintura de arrastre nativa; los dos sliders componen WM_PAINT en un bitmap transitorio acotado (fallback directo si no se puede asignar). Sin temporizadores ni caché residente. La causa exacta del ghosting y el resultado visual requieren prueba en Windows; no se afirma que los demás controles estén libres de defectos.
- 255: el campo «Ninguno» era HOTKEY_CLASSW, no EDIT. Se conserva HKM_SETHOTKEY/GETHOTKEY y captura nativa, con presentación GDI temática. Falta validar caret, combinaciones de modificadores y foco reales.
- 240–246: ActionPresentation amplía la API existente mediante ActionLayout (posición, alineación, tamaño, separación, padding horizontal/vertical, radio), color independiente y callback de dibujo opcional. El callback permite elegir familias externas al catálogo básico sin imponer dependencias de módulos. Se mantiene BN_CLICKED y dimensiones del HWND proporcionadas por el consumidor. El inspector inicial de Studio cambia posición/tamaño/color/icono/modo; no incluye aún todos los parámetros ni exportación C++.
- 258–263: GridStyle incorpora selección de celda, alineación centrada de valores, fondo de cabecera y expansión opcional de última columna. La matriz activa estas opciones, líneas verticales y alternancia. Selección por ratón y flechas; la edición sigue usando un único EDIT temporal con style_input. El cierre estático de grid incluye ahora input además de scrollbar. Las listas existentes conservan su estilo de filas. No se añaden HWND por celda.
- Se conserva la notificación GDI sin cambios.

## Pendientes
- 240–249: selector directo de las 122 entradas e inspector integral, tamaños automáticos, migración de todos los pintores de encabezado/navegación y barra de herramientas.
- 250–257: ejecutar pruebas Win32, revisar captura/teclado/ratón, auditar todos los controles dinámicos y EDIT, rendimiento e invalidación fina.
- 258–280: combinación vertical, selección rectangular múltiple, copia/pegado rectangular, editores de todos los tipos, congelación de columnas, inspector integral, pruebas de escala y rendimiento. Se conservan capacidades existentes (grupos horizontales, teclado, validación de edición, callback de opciones/booleanos, virtualización, TSV de filas). No confundirlas con una hoja Excel completa.
- Pendientes anteriores documentados en CONSOLIDACION_v0.8.7.md e ICONOGRAFIA_v0.8.8.md siguen abiertos hasta verificación.

## Validación
GCC Release y Debug con UBSan: 21/21 pruebas portables por configuración. Pruebas Win32 ampliadas pero no ejecutadas: no hay SDK Windows ni MSVC disponible en el entorno de preparación. Compilar y comprobar en GitHub Actions, luego validar apariencia y arrastre con LedoGDIStudio. No se han medido RAM/CPU en Windows.
