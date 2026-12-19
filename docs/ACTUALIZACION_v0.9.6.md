# GDIEngine v0.9.6 — Verificación geométrica del recorte

Base: v0.9.5. Registro CI `logs_136300069705.zip`: Windows x64 compila; 12/13 pruebas. El recuento anidado permanece 10/10, después de liberar 8/8 y tras destruir el destino 6/6. La referencia nativa aborta en la línea 68, antes de comprobar el recuento del recorte. No se conoce el retorno real de IntersectClipRect en ese registro.

- Acepta SIMPLEREGION o COMPLEXREGION en el recorte rectangular auxiliar; NULLREGION y ERROR siguen siendo fallos. Registra el retorno numérico en cada primer ciclo o fallo.
- Verifica los 8000 píxeles de cada destino nativo y del motor: rectángulos disjuntos, hueco, bordes y fondo. Mantiene la comprobación de restauración del recorte y sus límites exactos.
- Conserva la comparación estricta de recursos después de los ciclos completos nativos y del motor. No introduce tolerancia de un objeto.
- No modifica código de producción, SSE2, DIBSection reutilizable ni BitBlt.

Referencia: Microsoft Learn, IntersectClipRect; antecedente de interoperabilidad Wine, gdi32/tests (2019-12-19), https://www.winehq.org/pipermail/wine-devel/2019-December/157177.html.

Pendiente: ejecución Win32/MSVC y validación visual; no se declara resuelta la diferencia de un objeto de v0.9.4.
