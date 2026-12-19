# GDIEngine v0.9.2 — DIBSection reutilizable

Base: v0.9.1.

## Arquitectura

`DibSurface` se define en `GDIResources.hpp`, conservando la API cuadrada de `GDIEngine.hpp` por inclusión y añadiendo capacidad rectangular y stride explícito. `paint_region` conserva el clip final del destino, traslada coordenadas de la zona sucia y restaura el estado del HDC de trabajo. `paint_frame` obtiene el rectángulo cliente y delega. Las superficies se crean bajo demanda; el contenido no se considera válido entre pinturas. El buffer se inicializa desde el destino antes de componer. No se añade un bitmap por HWND, un hilo, un temporizador ni una DLL.

Cachés por hilo de interfaz, con techos de almacenamiento de píxeles (no mediciones de working set):

| Rol | Techo retenido |
|---|---:|
| Frame/owner-draw | 4 MiB |
| Raster suave y subida de color | 256 KiB |
| Trazos alfa | 512 KiB |

El total máximo nuevo retenido es 4.75 MiB por hilo activo, aparte de las superficies GlyphCanvas que ya existían y la contabilidad GDI. No es una reserva al inicio. Los buffers grandes o pinturas reentrantes usan una superficie temporal dentro del límite previo de 4096 x 4096 por eje y 4 194 304 píxeles. Si no es posible componer, se conserva el dibujo directo. `release_paint_surfaces()` libera los buffers ociosos del hilo; se llama al destruir el encabezado común y puede llamarse después de destruir una GUI sin encabezado. La destrucción del hilo también libera los recursos.

## Alcance

- `WM_PAINT` de controles personalizados: check/radio, pestañas, expansores, separadores, barras de desplazamiento, grid, paleta, selector múltiple, tooltip y control numérico, además de los que ya usaban `paint_frame` (v0.9, navegación, sliders, progreso, ventanas y OSD).
- Owner-draw interno: acciones, botones de encabezado, selector de color, diálogo y notificaciones.
- Studio: todas las páginas de componentes, progreso y demo de barras de desplazamiento.
- Raster suave: escribe los píxeles en un DIB reutilizable con stride correcto, tras `GdiFlush`, y transfiere mediante BitBlt. El muestreo multicolor conserva su cálculo original.
- Trazos: DIB reutilizable con alfa premultiplicado y `AlphaBlend`; no se modifica la mezcla de alfa. Selector de color: `BitBlt` a tamaño original, `StretchBlt` para escalado y `StretchDIBits` de respaldo. Las imágenes entregadas como HBITMAP al consumidor siguen siendo independientes.
- GlyphCanvas: conserva la composición SSE2 (o referencia escalar si se configura), las máscaras y BitBlt originales; no se incorporan AVX ni nuevas instrucciones. SSE2 no se impone a DrawTextW, primitivas GDI ni a mezclas multicolor. Los rellenos simples, controles nativos de Windows y WM_PRINTCLIENT no requieren otra composición. Los pintores que reciben HDC se pueden componer con `paint_region` en el anfitrión.

## Validación

29/29 pruebas portables de Release aprobadas (Linux), incluida coverage_composition. Pruebas Win32 nuevas en gdi_tests.cpp: reutilización de HDC, pintura reentrante, clip disjunto, stride del raster y liberación de objetos. Las pruebas Win32, el benchmark de rendimiento y la comparación visual claro/oscuro deben ejecutarse con MSVC en Windows; no se afirman resultados de RAM, FPS ni ausencia de parpadeos sin esa validación.
