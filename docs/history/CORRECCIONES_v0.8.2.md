# v0.8.2 — Diagnóstico del balance de recursos en listas

La ejecución MSVC x64 Release de v0.8.1 obtuvo 38/39 pruebas. Falló exclusivamente `ledo_gdi_list_gdi`, por desigualdad del recuento GDI; la prueba de arranque de Studio pasó. El registro no incluye los recuentos, por lo que no demuestra ni descarta una fuga real.

La prueba anterior tomaba la referencia antes del primer dibujo. Se inspeccionaron los pintores de listas, GlyphCanvas, DibSurface y DrawContext: no se identificó una fuga inequívoca en sus rutas normales. La inicialización diferida de objetos o fuentes de Windows es una hipótesis, no una causa confirmada.

La prueba revisada conserva la comprobación visual de 17 iconos en 4 tamaños y 2 temas y el detalle blanco. Registra recuentos GDI/USER en frío y tras un calentamiento completo; exige igualdad exacta después de 3 ciclos completos de creación/dibujo/destrucción, 8 repintados completos y 50 repintados de widgets. Comprueba además la restauración de fuente, pluma, pincel y bitmap del DC en cada cuadro y el recuento tras la destrucción final. No se permite tolerancia ni se omite la prueba. Si hay diferencias, imprime fase y recuentos esperados/reales. Un crecimiento exclusivo durante el primer uso requiere interpretación adicional; la prueba no garantiza ausencia de toda fuga única.

No se modifican pintores de producción ni se añaden dependencias. Se actualiza el número de versión de CMake y Studio. Pendiente: ejecutar nuevamente MSVC/CTest y verificar el resultado de la prueba en Windows.
