# GDIEngine v0.9.8 — ampliación de Studio, componentes técnicos y exportación

## Uso

- Diseñador visual: Ctrl+clic selecciona varios nodos o grupos; Ctrl+A selecciona todo; Ctrl+C/V/D copia, pega y duplica; Supr elimina; flechas desplazan. Las operaciones de edición están también en **Herramientas → Editar selección**. Se conserva el historial anterior.
- **Herramientas → Editar selección** permite alinear, distribuir, agrupar/desagrupar, traer al frente/enviar al fondo y aplicar preajustes de anclaje. En arrastre individual aparecen guías de proximidad.
- **Herramientas → Icono del botón** permite elegir un Glyph del catálogo básico. **Plantillas** carga uno de tres documentos de ejemplo y permite deshacer.
- **Controles técnicos**: TreeView, PropertyGrid, RotaryKnob, ScatterChart, PolarChart, DatePicker, TimePicker. Los datos de catálogo son de demostración; las APIs independientes permiten proporcionar datos reales en C++.
- **Herramientas → Exportar proyecto C++**: elige un nombre. Se crea una carpeta nueva `Nombre-project` con fuentes, recursos, CMake, CI, diseño, settings y README. No se sobrescribe ninguna carpeta existente. El nombre del ejecutable se sanea como identificador ASCII. La app generada requiere una copia de GDIEngine v0.9.8 (ruta `GDI_ENGINE_SOURCE`); en GitHub Actions incluye el motor bajo `GDIEngine/`. F6 cambia tema y guarda el estado. En proyectos reales, editar `Events.cpp` y sustituir datos de ejemplo.
- Rendimiento: `paint_cache_stats()` expone memoria DIB retenida por función. `set_paint_cache_limits({frame,raster,stroke})` reduce los límites por hilo. Cero usa DIB transitorios sin desactivar doble búfer. `release_paint_surfaces()` sigue disponible al cerrar la GUI. Los límites máximos conservados son 4 MiB / 256 KiB / 512 KiB.

## Validación

31/31 pruebas portables en Linux x64, Release; segunda compilación y 31/31 pruebas con `-march=sandybridge -mno-avx -mno-avx2` (sin instrucciones AVX). Se comprobaron selección/edición, formatos v1/v2, proyección científica, calendario, plantillas, generación de fuentes, composición de cobertura y módulos. El generador de fixtures también produjo los dos proyectos completos en Linux. El workflow exhaustivo contiene la compilación y smoke de ambos proyectos con MSVC. Se ampliaron `gdi_tests.cpp` y `generation_tests.cpp` sin retirar sus comprobaciones estrictas. No se ejecutaron los nuevos tests de Windows en Linux ni se realizó comprobación visual, CPU, RAM o latencia en un equipo físico.

Consulta [la auditoría completa de los 52 puntos](AUDITORIA_v0.9.8_52_PUNTOS.md), incluyendo requisitos parciales y pendientes. Se mantiene GDI puro, SSE2, enlace estático, DIBSection/BitBlt y el motor original de estilos. No hay nuevos hilos ni temporizadores permanentes.
