# v0.8.13 — Limpieza estructural del motor

Base: v0.8.12. Los 310 puntos continúan autorizados; esta revisión no los declara completos.

## Decisiones
- Se prioriza la arquitectura del motor, sin mantener API antiguas únicamente por compatibilidad con consumidores.
- Se elimina la segunda implementación de pestañas (`create_native_tabs`, su pintor y subclass). Usar `create_tabs`. El subconjunto TCM de esta última no equivale a toda la API nativa; la accesibilidad necesita validación propia.
- Se retiran `style_rounded_dropdown`, `rounded_dropdown_style`, `draw_rounded_dropdown_item`, `predator_style::draw_combo_item` y `predator_style::style_for`. Usar la fábrica `create_rounded_dropdown` y `set_dropdown_theme`; la máscara de estilos pertenece a la fábrica. No se requiere WM_DRAWITEM para el desplegable propio.
- `detail/LedoGDIClipboard.hpp` centraliza el límite y la propiedad de memoria del portapapeles Unicode. Grid y LogView dejan de duplicar la transferencia de memoria. No se añaden módulos, hilos, temporizadores ni memoria persistente.
- Se elimina el HWND almacenado sin lecturas en LogView.
- Se actualiza el README; 20 notas se reubican en `docs/history/` y conservan sus bytes originales. Los nombres y rutas citados dentro de las notas corresponden a su versión histórica.
- Se mantienen los módulos y pruebas que aportan funciones distintas. Las listas/tablas clásicas todavía ofrecen contratos propios no completamente sustituidos por Grid; no se eliminan sin comprobar equivalencia funcional. No se retira ningún CPP completo ni icono en esta revisión.

## Validación
- GCC Release: 21/21 pruebas portables.
- GCC Debug con UBSan: 21/21 pruebas portables.
- Manifiestos de fuentes y pruebas: incluidos en ambas suites.
- Búsqueda estática: sin referencias activas a las API retiradas en include/src/examples/tests.
- MSVC/Win32, accesibilidad, RAM/CPU/GDI/USER, funcionamiento del portapapeles y apariencia visual: pendientes de validación en Windows. No se afirma una reducción de memoria residente ni de tiempo de CPU sin medición.

## Actualización
Reemplazar el árbol por el ZIP completo, o aplicar el diferencial y eliminar exactamente las rutas del manifiesto de eliminaciones que acompaña a la entrega. No mezclar cabeceras o bibliotecas de distintas versiones.
