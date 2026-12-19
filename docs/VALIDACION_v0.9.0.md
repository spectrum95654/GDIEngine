# Validación de v0.9.0

## Ejecutado en el entorno de entrega

- Configuración CMake portátil, compilación Release con GCC/C++17 y CTest: **29/29** pruebas aprobadas.
- Nueva prueba `studio_model`: viewport, histograma, layout adaptable, serialización de paneles (versiones 1 y 2), interpolación, documento de 14 tipos, validación de entradas, historial, exportación C++, etiquetas, búsqueda de acciones, localización y comparación de píxeles.
- Pruebas existentes del catálogo, caché, composición, layout, selección de módulos y manifiesto de archivos conservadas.
- Los archivos del catálogo, geometría y renderizador de iconos de v0.8.47 no se modifican.

## Preparado, pendiente de ejecución en Windows

`tests/win32/generation_tests.cpp` se registra en la suite completa y en las pruebas rápidas de GitHub Actions. Cubre la creación de controles, eventos de navegación, selector, contraseña, tags, atajos, paleta, accesibilidad, coexistencia de animaciones, región invalidada, pintura de gráficos/widgets, determinismo de píxeles y estabilidad de objetos GDI/USER. El smoke test de Studio recorre las dos páginas nuevas, temas claro/oscuro y tamaños de ventana.

No se ejecutó MSVC, GDI, UI Automation real ni Studio en este entorno Linux. Tampoco se generó un ejecutable Windows. La instalación de un compilador alternativo no fue posible por falta de conexión a los repositorios de paquetes. Los resultados portátiles no validan la compilación nativa ni la apariencia real.

La regresión visual nueva compara renderizados repetidos en la misma máquina; no es aún un conjunto de imágenes de referencia aprobadas para todos los DPI. La validación manual recomendada incluye DPI 100/125/150/200 %, alto contraste, Narrador, drag/drop del diseñador, guardado y apertura de archivos y prueba de aplicaciones consumidoras.

## Comandos

```sh
cmake -S . -B build-portable -DGDI_ENGINE_PORTABLE_TESTS_ONLY=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-portable --parallel 4
ctest --test-dir build-portable --output-on-failure
```

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DGDI_ENGINE_BUILD_STUDIO=ON -DGDI_ENGINE_TESTS=ON
cmake --build build --config Release --parallel 2
ctest --test-dir build -C Release --output-on-failure
```
