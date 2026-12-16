# v0.8.18 — Encabezado e iconografía técnica

## Corrección de CTest Windows

El registro de v0.8.17 confirma que 40 de 41 pruebas de Release se superaron. `ledo_gdi_window` falló por una expectativa obsoleta (`32 × 30` a 96 DPI) en `tests/win32/window_tests.cpp`. Se conserva el nuevo encabezado y se corrigen las expectativas a 28 × 26 (96 DPI) y 42 × 39 (144 DPI), con comprobación explícita de las constantes aprobadas, de ambos botones y del rectángulo real de pintura. No se omite ninguna prueba.

## Iconos

- USB: tridente vertical, terminales sólidos separados, flecha triangular, círculo y cuadrado; remate inferior circular. No se cambia el icono independiente USB-C PD.
- Bluetooth: diagonales alineadas y márgenes consistentes.
- GPU: una sola geometría para Glyph::Graphics y PredatorGlyph::PowerGpu.
- Batería: contorno compartido por carga y nivel, con terminal sólido; nivel sin cambios de significado.
- Ventilador: variante compacta de tres aspas para tamaños de hasta 24 px; se conserva el original a tamaños superiores.
- Termómetro: contorno continuo, columna de temperatura y bulbo.
- Candados: cuerpo compartido, apertura diferenciada; copiar, pegar y terminal con márgenes y proporciones revisados.

Las geometrías están en `include/detail/LedoGDITechnicalGeometry.hpp`. Se conserva GlyphCanvas, el catálogo de 122 entradas, los perfiles, OSD, antialiasing de gráficas y reparación del slider. No se añaden módulos, recursos de imagen ni dependencias.

## Validación

- GCC Release: 23/23 pruebas portables.
- GCC Debug con UBSan: 23/23 pruebas portables.
- Nueva prueba portable de geometrías (16, 20, 24, 32, 40, 48 y 92 px), comprobación de máscaras GPU equivalentes añadida a la prueba Win32 del catálogo.
- Pendientes: MSVC, CTest Win32 (42 pruebas previstas), validación óptica real de iconos y slider. Las pruebas geométricas no sustituyen la inspección del renderizado GDI.
