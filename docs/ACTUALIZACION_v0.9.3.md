# GDIEngine v0.9.3 — Ciclo de vida DIB

Base: v0.9.2. CI 50433051370: compilación x64 correcta, 12/13 pruebas Win32 aprobadas; `gdi_engine_gdi` falla en la comparación final de GetGuiResources (línea 174). El registro no informa el delta ni distingue entre recursos propios y estado interno de un DC aún vivo.

- `release_paint_surfaces()` marca las superficies activas para liberar al finalizar su préstamo. Las ociosas se liberan inmediatamente.
- Si falla RestoreDC en paint_region, se descarta la superficie en vez de reutilizar un contexto potencialmente contaminado.
- La prueba separa repintados anidados, clip disjunto, raster y liberación diferida. Registra recuentos y verifica la destrucción individual de HDC/HBITMAP, mantiene comparaciones exactas después de destruir cada destino y comprueba píxeles y estabilidad durante 100 iteraciones. No se introduce tolerancia de fugas ni se omiten pruebas.
- Se conservan SSE2, DIBSection y BitBlt, presupuestos y arquitectura.

La causa exacta del delta original no está confirmada: se requiere la ejecución de estas comprobaciones en Windows/MSVC. No se afirma que se haya eliminado el fallo hasta entonces.
