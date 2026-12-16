# Consolidación v0.8.7

Base: v0.8.6, validada por el usuario mediante GitHub Actions. Esta entrega incorpora una parte importante de los 219 puntos acumulados, no los declara completados. Las pruebas Win32 añadidas requieren ejecución con MSVC; las pruebas portables no ejercitan los pintores Win32.

| Puntos | Cambios en esta versión | Pendientes / validación |
|---|---|---|
| 1–100 | Se conserva el motor modular y catálogo anterior; geometría reutilizable para tarjeta de parámetros. | Completar la extracción de los paneles RGB, matriz editable, térmico con histórico y lista WUHideNative; inspector genérico, accesibilidad, cobertura integral y auditoría de rendimiento. |
| 101–108 | Slider nativo personalizado y doble rango comparten rasterizador; barra redondeada, variante neutra/azul, indicador circular, foco propio y estados; opción de superficie para tarjetas. | Valor numérico opcional integrado en el control genérico (demostrado con campo separado en tarjetas); paridad de estados y validación visual DPI. |
| 109–133, 139–147 | Progreso lineal/vertical, circular/semicircular y segmentado; grosor, radio/extremos, etiqueta dentro/fuera/oculta, colores semánticos, recorte del texto, modo determinado e indeterminado, página Studio de 14 variantes. Radio circular suavizado con foco y hover. | Comprobar suavizado, contraste, 0/100 %, etiquetas, extremos y comportamiento animado en Windows; medición de CPU/GDI. RadioButton aún no tiene todas las dimensiones configurables. |
| 134–138 | Entradas EDIT: ajuste vertical de área cliente según métricas de fuente y DPI, recálculo al cambiar fuente. | Validar texto, placeholder, stepper, iconos, campos HEX y estados en Windows a distintos DPI. |
| 148–166 | Estilo moderno de grid virtual, filas configurables, alternado, separadores, iconos/colores por celda, check de encabezado triestado, ajuste de columnas y copia; selección compacta sin HWND por fila. | Probar filtros, ordenamiento (responsabilidad del host), contraste, scroll, foco y todas las variantes. No se elimina la API ListView nativa de compatibilidad. |
| 167–181 | ParameterCardLayout reutilizable sin datos de hardware, espacios separados, icono configurable, campos y switch AUTO independientes en Studio. | Componente compuesto completo con ciclo de vida independiente, variantes ampliada/informativa demostradas y adaptación visual a ventanas estrechas. |
| 182–197 | Métricas visuales comunes, tamaños de fuentes/iconos, check cuadrado redondeado de 16 px y circular opcional con geometría común. | Migrar todos los tamaños históricos al sistema central; normalización óptica del catálogo completo y cobertura de fuentes por DPI. |
| 198–209 | FloatingNotice en módulo toast: ventana propia GDI, cuatro estados semánticos, posición, cierre, duración opcional, progreso, acción y ranura de apilamiento asignada por host. Se conserva la bandeja nativa. | Apilamiento automático/reflujo, pruebas de interacción, todos los estados y temas; la gestión de ranuras sigue siendo responsabilidad del host. |
| 210–219 | HeaderLayout de 32 px, icono 30, botones 32×30, iconos 20, radio 8, separación 3, título de una línea; panel Acerca de no modal con créditos desde botón i de Studio. | Validación visual Win32 y DPI, reutilización integral del panel Acerca de en otras aplicaciones. |

## Validación

- 21/21 suites portables en Release y 21/21 en Debug con UBSan (GCC).
- Se añadieron casos a las suites portables de geometría de encabezado, tarjetas y modelo de progreso y a las suites Win32 de grid, controles, progreso y notificación. No se elimina ninguna prueba.
- MSVC, CTest Win32, benchmark, auditoría de módulos aislados y ejecutable portable todavía no ejecutados en esta revisión. No se distribuye un EXE sin verificar.

## Integración

Se mantienen las opciones CMake y el enlace estático. No se introduce GDI+, Direct2D, WIC, dependencias externas ni procesos residentes. El nuevo rasterizador usa memoria temporal de pila para superficies pequeñas y asignación temporal para superficies mayores; el anillo se pinta por teselas pequeñas y evita áreas fuera de la región visible. Los controles no animados no requieren temporizador. El contenido de Studio es simulado, sin modificar el hardware ni Windows Update.

APIs destacadas: `set_slider_style`, `ProgressOptions`, `GridStyle`, `grid_set_style`, `grid_set_visual`, `grid_fit_columns`, `grid_copy_selection`, `ParameterCardLayout`, `FloatingNotice`, `HeaderConfig::logical_height`. El título del encabezado ya no dibuja el campo de créditos heredado. El parámetro se conserva por compatibilidad de código fuente.
