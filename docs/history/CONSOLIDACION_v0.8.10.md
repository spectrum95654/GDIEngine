# Consolidación v0.8.10 — selección y composición

Base: v0.8.9. Se mantienen en reserva los puntos 281–310. No se eliminan archivos ni se añaden módulos de ejecución.

## Cambios
- 240, 249: el inspector de Studio selecciona las 122 entradas de las cuatro familias; las etiquetas distinguen familia y función. Reutiliza las funciones existentes mediante callbacks, sin imponer dependencias adicionales al módulo action_buttons. Se comparte el catálogo de nombres entre páginas. No se han migrado aún los pintores especializados.
- 247: action_preferred_size calcula el tamaño natural de un botón según orientación, DPI, texto medido, icono y márgenes. El host sigue decidiendo el tamaño de ventana; no hay auto-redimensionamiento de HWND.
- 263–264, 275: selección rectangular mediante Mayús+clic o Mayús+flechas, API grid_select_cells y grid_cell_selection, borde de celda activa y desplazamiento horizontal automático al navegar. Selección rectangular y selección múltiple de filas/árbol son modos incompatibles. Al cambiar los datos, se invalida el ancla fuera de rango. Sin asignación por celda.
- 276 parcial: Ctrl+C copia exclusivamente el rectángulo de celdas como TSV en modo matriz; el modo lista sigue copiando filas completas. No se implementa pegado ni escape de tabulaciones/saltos de línea en valores; límite preexistente de 1 Mi caracteres.
- Se añaden pruebas portables de geometría y rangos y casos Win32 de navegación y selección. Las notificaciones GDI y la reparación de slider v0.8.9 se conservan sin cambios.

## Validación y pendientes
GCC Release y Debug UBSan: 21/21 cada uno. No hay MSVC/SDK Win32 en el entorno: la compilación Windows, la validación visual, el ghosting, la captura de atajos, el portapapeles y las mediciones GDI/USER/RAM/CPU requieren ejecución real. No se declara que todos los puntos aprobados estén cerrados.

Restan pegado seguro de rangos (requiere validación y transacción del modelo anfitrión), combinación de celdas, columnas congeladas, renderizadores adicionales de celdas, inspector completo, exportación de configuración, migración de pintores especializados, paneles compuestos, auditorías de accesibilidad, iconografía y repintado, notificaciones apiladas, DPI y pruebas de rendimiento. Véanse los documentos de consolidación anteriores.
