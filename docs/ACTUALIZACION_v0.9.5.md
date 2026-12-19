# GDIEngine v0.9.5 — Referencia nativa de recorte GDI

Base: v0.9.4. CI Windows: 12/13 pruebas aprobadas; 29/29 portables. El recuento de 100 cuadros anidados es 10/10, después de liberar el búfer 8/8 y tras destruir el destino 6/6. Recorte complejo: 11/11 tras 100 cuadros; liberación del slot exitosa; destino activo 8→9; destrucción 6→7. No se conoce si el objeto extra es de Windows o del motor.

- Referencia Win32 independiente (CreateCompatibleDC, CreateDIBSection, SaveDC, regiones disjuntas, BitBlt, RestoreDC y destrucción comprobada) antes de la prueba del motor. Registra la diferencia del primer ciclo y exige estabilidad exacta tras tres ciclos nativos adicionales, cada uno con 100 repintados.
- Tres ciclos completos del motor deben volver exactamente al recuento nativo estabilizado. Si el nativo no reproduce la diferencia y el motor sí, la prueba sigue fallando. No se permite una tolerancia de +1. Se verifican los retornos de las API de regiones, el clip restaurado y los píxeles dentro/fuera del recorte. Diagnóstico del efecto de GetClipRgn separado en ambos caminos.
- Sin cambios en código de producción de renderizado: se conserva DIBSection reutilizable, SSE2, BitBlt, presupuestos y gestión de recursos v0.9.4. El problema no se declara resuelto hasta verificar el nuevo registro Win32; una diferencia nativa estable no demuestra por sí sola la ausencia de todas las fugas posibles.

Pendiente: MSVC, pruebas Win32 y comprobación visual en Windows.
