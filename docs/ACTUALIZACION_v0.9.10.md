# v0.9.10 — avance de controles y jerarquía de diseño

- Extiende Grid/TreeView existentes con columnas congeladas y casillas por nodo; añade modelo portable de proyección virtual de filas para filtros y agrupación.
- Añade gráfico científico con ejes Y múltiples, vectores, bandas de tolerancia y caché opcional por revisión.
- Añade modelos portables de transformación afín y composición de capas, con adaptadores GDI opcionales. No incorpora Direct2D, WIC, AVX ni dependencias externas. La ruta de composición nueva es escalar; las rutas SSE2 existentes se conservan.
- Añade calendario mensual de intervalo opcional.
- Añade jerarquía de contenedores, coordenadas relativas, edición de subárboles, selección jerárquica y exportación C++ con anclajes. El formato GDI-DESIGN 3 conserva lectura de v1 y v2; archivos nuevos no se garantizan legibles en GDIStudio anterior. Hacer copia de diseños antes de guardarlos con esta versión.
- Amplía las pruebas portables y añade pruebas Win32 que requieren ejecución en Windows.

## Pruebas realizadas

```sh
cmake -S . -B build-portable -DGDI_ENGINE_PORTABLE_TESTS_ONLY=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-portable --parallel
ctest --test-dir build-portable --output-on-failure
```

32/32 pruebas portables aprobadas en Linux. No se ha compilado con MSVC, generado un EXE de Windows ni medido rendimiento nativo. Consulte [la auditoría](AUDITORIA_v0.9.10_PENDIENTES.md) para el alcance exacto y las funciones no finalizadas.
