> Documento histórico: identificadores actualizados a la nomenclatura v0.8.0; los resultados y fechas corresponden a su versión original.

# Auditoría y reorganización — LedoGDIEngine v0.7.1

By Abel Elias Ledo Amachi. Base: `LedoGDIEngine_v0.7.0_source.zip` (120 archivos). Se conserva C++17, GDI + GlyphCanvas, MSVC x64 objetivo, 23 módulos opcionales y selección de iconos. No se añade funcionalidad ni dependencia de imágenes.

## Inventario y criterios de limpieza

- Las 26 unidades CPP de producción corresponden a los 3 archivos del núcleo y los 23 módulos. Se registran explícitamente una sola vez en `cmake/LedoGDISources.cmake`.
- 44 cabeceras públicas mantienen su ruta y nombre. Se incorporan 2 cabeceras auxiliares en `include/detail/` para consolidar algoritmos internos. No se elimina API pública sólo por no aparecer en los ejemplos/tests: pueden existir consumidores externos. Ejemplos: `MenuOwner` y wrappers históricos.
- 68 archivos se reubican; el manifiesto [MOVIMIENTOS_v0.7.1.md](MOVIMIENTOS_v0.7.1.md) identifica las rutas antiguas a retirar. No se detectaron archivos idénticos byte por byte ni se elimina definitivamente un módulo, test, recurso o documento. El README histórico se conserva separado del README actual. No hay binarios ni directorios de compilación en los ZIP.
- Se preservan las herramientas de desarrollo, separadas de la biblioteca; no se enlazan en consumidores normales. Los adaptadores específicos de Predator y listas están agrupados por origen. No se modifica su API ni se deshacen dependencias existentes sin validar a los consumidores.

## Redundancias concretas eliminadas

| Localización | Cambio |
|---|---|
| CMake raíz y `cmake/LedoGDIDevelopment.cmake` | Registro de tests, flags, runtime y demos mediante funciones reutilizables; conserva nombres de targets y opciones. El total de los archivos de configuración CMake pasa de 402 a 296 líneas (-106, aproximadamente -26,4%). |
| `cmake/LedoGDISources.cmake` | Registro único de rutas CPP, sin enumeración duplicada por configuración. |
| `LedoGDIHistory.hpp`, `LedoGDIAdvancedModel.hpp` | Reducen muestras mediante el mismo `detail::PixelBucket`; conserva primera, última, mínimo, máximo y discontinuidades, sin heap. Mantiene valor junto al índice, evitando relecturas del anillo al buscar extremos. No modifica el criterio de coordenadas de cada modelo. |
| `LedoGDITheme.cpp`, `LedoGDIDropdown.cpp`, `LedoGDIRoundedCheckbox.hpp` | Consulta de contraste alto compartida; las paletas conservan sus colores previos (incluido el fondo deshabilitado particular del dropdown). |
| `LedoGDIWindow.cpp` | Paleta de encabezado reutiliza colores comunes de `window_theme`; preserva colores particulares de hover y presión. |
| `LedoGDIPredatorStyle.hpp` | Evita una pasada de relleno de fondo redundante en el switch conocido. |
| `LedoGDIPredatorWidgets.cpp` | Usa `history_ranges` existente, no un segundo array de duraciones. |
| `LedoGDIInput.cpp` | Una sola comprobación de habilitación y sólo lectura para las flechas numéricas. |
| `LedoGDIColorPicker.cpp` | Conserva pinceles al recibir el mismo tema, recreándolos sólo si cambia su color o falta el recurso. |
| `LedoGDIControls.cpp`, `LedoGDIPredator.cpp` | Retirada de inclusiones no necesarias. |

No se afirma una reducción global de líneas fuente: extraer utilidades, documentación y añadir tests puede incrementar el total físico. Tampoco se infiere consumo de RAM a partir de tamaño de ZIP. No se eliminan pintores que tengan geometría distinta ni mecanismos nativos de compatibilidad sin comprobarlos visualmente.

## Validación ejecutada

- Base v0.7.0: 17/17 pruebas portables GCC Release.
- v0.7.1: 18/18 GCC Release, 18/18 GCC Debug + UBSan, 18/18 Clang Release.
- `ledo_gdi_repository_layout`: comprueba que todas las unidades de producción están registradas una sola vez y que los manifiestos de pruebas corresponden a sus carpetas. Pruebas existentes de selección y grafo de dependencias preservadas.
- `ledo_gdi_advanced_model`: 500 casos pseudoaleatorios adicionales de reducción, contrastados con un modelo independiente; además de la prueba original de selección y extremos.

## Pendientes y límites

No se dispone de MSVC/SDK ni escritorio Windows en este entorno. La suite portable no compila los CPP Win32. GitHub Actions conserva sus jobs y nombres de artefactos; su ejecución sigue pendiente. No se certifican fugas GDI/USER, RAM/CPU, tiempos, DPI, accesibilidad o apariencia. No se han compilado ni modificado los consumidores. Si algún consumidor referencia archivos CPP directamente, debe actualizar sus rutas según el manifiesto y recompilar. La limpieza no equivale a probar la inexistencia de código inalcanzable en todos los consumidores o configuraciones.
