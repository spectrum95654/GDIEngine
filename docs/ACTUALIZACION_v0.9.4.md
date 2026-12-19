# GDIEngine v0.9.4 — Verificación de destrucción GDI

Base: v0.9.3. Registro Windows, commit ac2ca2a8b775e3cdb719820fb317c34fa8bcf5e1: 12/13 pruebas Win32 aprobadas; `gdi_engine_gdi` registra 10 objetos esperados y 10 reales al calentar la caché y tras 100 repintados anidados. Falla antes de comprobar el recuento tras liberar, en GetObjectType (línea 32). No se conoce qué identificador produjo el fallo ni el delta tras liberar.

- `DibSurface::reset_checked()` comprueba DeleteDC y DeleteObject, conserva la propiedad de recursos cuya eliminación falla y evita reutilizar una superficie parcialmente liberada. Se conserva reset().
- El slot registra fallos de liberación y permite reintentar; descarta el DC si SaveDC falla.
- Se reemplaza la consulta de identificadores destruidos por comprobaciones de resultado de API, estado de superficie y recuentos exactos. Se mantienen repintado anidado, recorte, raster y liberación diferida; se añaden 100 ciclos de creación/destrucción con comparación exacta tras cada ciclo.
- SSE2, BitBlt, presupuestos de caché y apariencia se conservan. No hay tolerancias de fugas.

Referencia histórica: https://learn.microsoft.com/en-us/archive/msdn-magazine/2001/march/resource-leaks-detecting-locating-and-repairing-your-leaky-gdi-code (GetObjectType y caché; no demuestra la causa concreta de este runner).

Pendiente: CI Windows/MSVC y validación visual.
