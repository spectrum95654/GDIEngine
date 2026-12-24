# GDIEngine — reglas para consumidores y colaboradores

- Consultar README.md, docs/catalogo/inventario.json y las cabeceras públicas antes de crear nuevos controles, iconos o renderizadores. Las declaraciones C++ son la referencia normativa.
- Arquitectura obligatoria del motor: GDI + SSE2 + DIBSection reutilizable + BitBlt. No añadir StretchBlt, StretchDIBits, SetDIBitsToDevice, AlphaBlend ni backends alternativos a producción. Los cálculos geométricos y residuos SIMD pueden ser escalares. Las comparaciones de referencia se limitan a pruebas y benchmarks.
- C++17 / Windows x64, biblioteca estática modular. No introducir servicios, frameworks web ni dependencias gráficas adicionales. Mantener las familias de iconos existentes y las métricas, tema, DPI y estados del motor.
- Usar notificaciones simbólicas y verificar los resultados de creación y pintura. Mantener la propiedad de HWND, recursos y callbacks en el hilo de interfaz correspondiente. Registrar el ciclo de vida cuando corresponda.
- Actualizar tools/catalog_components.tsv y regenerar el catálogo con tools/build_catalog.py cuando cambien las APIs; conservar documentación, historial y auditoría por separado.
- Ejecutar las pruebas portables y la política de renderizado; los cambios nativos se comprueban con los workflows Windows. No dar por comprobado un comportamiento que no se haya ejecutado.

- Asistencia visual C++: editar un único archivo fuente a la vez; no ejecutar el código importado ni reescribirlo. Conservar regiones desconocidas, usar rangos de literales, historial y revisión antes de guardar. Campos calculados, predeterminados, bucles compartidos o referencias externas no deben materializarse como literales ni sobrescribirse; ampliar reconocimiento con pruebas de consumidores reales. Reutilizar el registro de componentes y las páginas Predator existentes; no duplicar pintores ni introducir un segundo motor.
