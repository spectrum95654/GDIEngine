# Validación y herramientas de desarrollo

## Comandos de validación

```powershell
cmake -S . -B build-test -G "Visual Studio 17 2022" -A x64 -DGDI_ENGINE_TESTS=ON -DGDI_ENGINE_BUILD_STUDIO=ON
cmake --build build-test --config Release
ctest --test-dir build-test -C Release --output-on-failure
```

Validación de modelos en cualquier plataforma con compilador C++17:

```sh
cmake -S . -B build-portable -DGDI_ENGINE_PORTABLE_TESTS_ONLY=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-portable
ctest --test-dir build-portable --output-on-failure
```

Para regenerar el catálogo, ejecutar `python tools/build_catalog.py` con Python 3 y un compilador C++17 accesible como `c++` (por ejemplo en Linux). Los consumidores del motor no necesitan Python. Las descripciones curadas residen en `tools/catalog_components.tsv`; la generación comprueba la correspondencia con los tipos del diseñador y extrae las cabeceras del código actual.


