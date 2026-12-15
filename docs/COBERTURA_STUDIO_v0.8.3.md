# Cobertura Studio v0.8.3

Objetivo: un único ejecutable Win32 x64 portable, sin dependencias propias de ejecución, con los módulos e iconos completos. No se modifica la lógica de producción en esta versión. Los datos del catálogo son simulados. Studio sigue siendo opcional y desactivado por defecto.

## Inventario por módulo (23 opcionales + core y UI)

| Módulo | Página / interacción disponible |
|---|---|
| core | Iconos: 37 entradas básicas, tamaños y color mediante catálogo existente; renderizador |
| UI | Tarjetas, estados, botones, paneles y texto; encabezado y navegación de Studio |
| controls | Controles, Tarjetas y extras, Tarjetas originales: toggles, sliders, doble rango, segmentado, split, toolbar |
| chart | Gráficos e históricos, Tarjetas y extras, Tarjetas originales: temperatura, barras verticales, sparkline |
| predator_icons | Iconos: 56 entradas; OSD y bandeja |
| predator_widgets | Tarjetas originales: 5 perfiles y 5 módulos, RGB: teclado y auxiliares, OSD, ventana de prueba: menú de históricos |
| color_picker | Iconos y RGB: diálogo de color, paleta RGB/HEX |
| curve | Curvas y matrices: editor de puntos; Telemetría gráfica: marcadores y dos series distintas |
| list_icons | Iconos: 17 entradas |
| list_widgets | Listas originales: contador, encabezado, selección, detalles y pintor de acción |
| fonts | Fuentes GDI de Studio y encabezado; WindowFonts se verifica en prueba desktop, sin página independiente |
| options | Selección mediante dropdown; opciones numéricas se verifican en prueba desktop, sin demostración específica de item data |
| panel | Expansión en tarjetas, panel en Curvas y matrices; resize_client y show_group se verifican en prueba desktop |
| toast | OSD y bandeja: texto y 13 estados, cierre por tiempo y al abandonar la página |
| tray | OSD y bandeja: añadir, solicitar notificación, retirar; reenvío TaskbarCreated |
| window | Encabezado principal y ventana de prueba con acciones, minimizar, maximizar y cerrar |
| scrollbar | Scrollbars y desplazamiento del catálogo |
| dropdown | Controles, RGB, tarjetas, OSD y selector compacto de navegación |
| dialog | Acciones y diálogos: información, confirmación y error |
| action_buttons | Acciones y diálogos: los 12 botones, deshabilitado, foco, hover, pulsación |
| popup | Controles: menús, cascada y selección múltiple |
| input | Controles, Tarjetas y extras: entrada, decimales, stepper, validación y búsqueda |
| tooltip | Navegación, botones y barra de herramientas; tooltips bajo demanda |
| widgets | Controles, Tarjetas originales, Curvas y matrices: progreso, radios, tabs, tarjetas, estados, panel técnico, splitter |
| grid | Controles, Tarjetas y extras, Curvas y matrices: virtualización, registros, árbol, propiedades, matriz agrupada |

Nota: el manifiesto contiene 23 módulos opcionales según el listado CMake; core y UI son siempre enlazados. El catálogo permite probar los componentes principales, no todas las combinaciones de API. Los marcadores se prueban en el pintor térmico separado y no están integrados todavía en el editor interactivo. Las tarjetas de ventilación son composiciones de demostración y no una extracción exacta del diseño de PredatorNative. El panel expandible de tarjetas usa los controles existentes, no implementa una reordenación general de todas las tarjetas. La lista original prueba el pintor con selección y expansión de datos; no es un cliente completo de Windows Update. Variantes horizontales de gráficos, opciones numéricas, fuentes y ciertas primitivas se prueban en tests o siguen pendientes de demostración manual exhaustiva. No se certifica cobertura del 100 %.

## Distribución

`tools/build-studio-portable.ps1`: configura pruebas OFF y Studio ON, compila el target único, ejecuta --smoke y copia solo el EXE a dist. /MT en Release, biblioteca y recursos integrados. GitHub Actions conserva las pruebas separadas y publica únicamente el EXE tras la validación.

## Validación

Pruebas portables y verificación de ZIP ejecutables en Linux. Compilación MSVC y ejecución real de las 13 páginas pendientes; el smoke recorre todas las páginas y solicita repintado claro/oscuro sin mostrar OSD ni crear iconos de bandeja de forma automática. No equivale a validación completa de interacción, DPI o recursos Windows.
