# Auditoría de importación visual — v0.9.14

Base: GDIEngine v0.9.13. Se usaron los tres ZIP entregados por el autor como casos de prueba, sin modificar ni incorporar sus fuentes al motor. El editor continúa trabajando con un archivo cada vez.

## Diagnóstico

El analizador anterior aceptaba los archivos como texto, pero en muchos casos devolvía cero nodos o exclusivamente muestras sin geometría editable. No es una prueba del diálogo de apertura de Win32. Las aplicaciones reales utilizan miembros de estructuras, ayudas de layout, constantes y diseños separados.

| Archivo | Antes (nodos / editables) | Ahora (nodos / con algún campo editable) |
|---|---:|---:|
| PredatorNative `apps/PredatorSettings/controls_panel.hpp` | 2 / 0 | 33 / 11 |
| PredatorNative `apps/PredatorSettings/cooling_panel.hpp` | 0 / 0 | 12 / 1 |
| PredatorNative `apps/PredatorSettings/hotkeys_panel.hpp` | 1 / 0 | 9 / 1 |
| EliteHotkeys `src/ui/Panel.cpp` | 0 / 0 | 10 / 0 |
| EliteHotkeys `src/ui/PanelLayout.h` | 0 / 0 | 40 / 40 |
| EliteHotkeys `src/ui/TrayMenu.cpp` | 0 / 0 | 2 / 2 |
| AJ159APEXControl `src/EditorPage.cpp` | 0 / 0 | 75 / 49 |
| AJ159APEXControl `AjazzControl.cpp` | 3 / 0 | 5 / 0 |

## Pruebas con fuentes originales

Herramienta reproducible `tools/audit_source_import.cpp` (solo desarrollo; no se enlaza ni distribuye como parte de GDIStudio). Compilación portable C++17 del analizador y recorrido de los archivos CPP/HPP/H/CXX de cada ZIP extraído. Se probaron apertura, salida sin cambios idéntica byte por byte y, para cada campo literal habilitado, incremento de una unidad, generación de parches, relectura y deshacer hasta recuperar los bytes originales. No se escribió ningún archivo de los consumidores.

| Aplicación | Archivos leídos | Aceptados | Nodos | Geometría resuelta | Nodos editables | Ediciones probadas |
|---|---:|---:|---:|---:|---:|---:|
| PredatorNative | 123 | 123 | 69 | 17 | 13 | 52 |
| EliteHotkeys | 35 | 35 | 56 | 42 | 42 | 127 |
| AJ159APEXControl | 33 | 33 | 83 | 49 | 49 | 154 |
| **Total** | **191** | **191** | **208** | **108** | **104** | **333** |

El recuento incluye muestras de posición desconocida y geometrías declarativas; no equivale a controles reales completos ni a ventanas reconstruidas. El analizador anterior reconocía 13 nodos, ninguno editable, en el mismo conjunto. La suite portable CMake Release pasa 35/35 pruebas, incluyendo la auditoría de política gráfica y los nuevos casos de regresión en `studio_source`.

## Cómo probar en Studio

Abrir la página Asistencia visual C++; empezar por `controls_panel.hpp`, `cooling_panel.hpp`, `TrayMenu.cpp`, `PanelLayout.h` y `EditorPage.cpp`. El grupo inicial prioriza los elementos editables. El selector muestra línea y estado. Los campos deshabilitados se conservan. Las llamadas `p` y los `Box` aparecen como geometría rotulada, no como tipos de control inferidos. Seleccionar Comparar o revisar el diff antes de Guardar como.

## Límites y validación pendiente

- El reconocimiento sigue siendo léxico y acotado. No resuelve includes, macros ni expresiones arbitrarias; no reconstruye proyectos completos. Los casos externos quedan en muestra o no se reconocen. No se certifica una correspondencia visual completa con PredatorNative.
- Las dependencias calculadas de un Box se vuelven a evaluar al reabrir o guardar; no se recalculan durante cada arrastre. Una modificación geométrica puede afectar a otros cálculos o infringir static_assert del consumidor; compilar el consumidor antes de aplicar cambios.
- Los bucles reconocidos comparten código y se representan sin escritura. No hay edición de colores, fuentes, iconos o inserción automática todavía.
- No se ha compilado la interfaz Win32 con MSVC ni se ha ejecutado GDIStudio en Windows en esta revisión. Las pruebas portables comprueban el modelo y la preservación de bytes, no la interfaz ni equivalencia semántica de C++ arbitrario.
- No se cierran los pendientes anteriores de motor y diseñador. Se mantiene el único motor GDI + SSE2 + DIBSection reutilizable + BitBlt y el inventario actualizado; ningún cambio en el renderizador de aplicaciones.
