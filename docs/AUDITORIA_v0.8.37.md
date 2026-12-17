# GDIEngine v0.8.37 — puntos 47, 67 y 68

Base: GDIEngine v0.8.36 validado por el usuario en Windows. No se modifica PredatorNative v0.5.85 ni se cambia ninguna operación HID/WMI/ACPI. No se incorporan librerías de terceros, procesos residentes ni polling.

## Auditoría de equivalencias y cambios

| Punto | Referencia existente | Cambio |
|---|---|---|
| 47 | `place` ya evitaba geometrías idénticas, pero llamaba a `MoveWindow(..., TRUE)`; páginas Studio tenían CS_HREDRAW/CS_VREDRAW. | `LiveLayoutScope` aplica SetWindowPos sin UpdateWindow inmediato durante el arrastre, con geometría síncrona. `ChildLayoutBatch` agrupa cabecera y navegación con DeferWindowPos y fallback. Se evita mostrar/ocultar controles que ya están en el estado deseado; se omiten actualizaciones idénticas de barras de desplazamiento. El viewport usa fondo del tema y no borra antes de pintar. Los diseños dependientes del tamaño invalidan de manera explícita; se compone fuera de pantalla contenido de las páginas más complejas. Se reconcilia el dibujo al salir del redimensionamiento; maximizar sigue usando la ruta normal. |
| 67 | `TextToast`, 13 trazados `predator_geometry::osd` y 4 estados batería/ALS. | Un pintor compartido `paint_osd`, expuesto en GDIOsd.hpp, para los 19 estados. No se importan iconos externos. 156×156 DIP, radio 7 DIP (diámetro existente 14), borde 1 DIP, glifos históricos 70 DIP y batería/ALS 58 DIP; nombres 14, estados 12, números 22 DIP, peso normal. Se usa la paleta efectiva del propietario (incluido alto contraste). OSD genérico de texto sigue siendo 240×48 DIP, ahora con tema y fuente compartidos. |
| 68 | Candado Mayús/Num ya existente. | Extraer su contorno sin alterar trazados; añadir una flecha vertical al candado para ScrollOn/ScrollOff. IDs nuevos 17/18, sin renumerar otros estados. `show_scroll_lock(owner, enabled)` recibe el estado ya detectado por el anfitrión. |

No se crea otro motor de OSD. La API legacy `show_icon` y el callback `draw_osd_surface` mantienen sus firmas; este último tiene tema oscuro por defecto porque no recibe un HWND. Los anfitriones que requieran tema heredado usan `show_osd`. Los 19 estados se muestran en el catálogo Studio a tamaño completo, en el tema activo. Los datos de batería y de teclas son demostrativos en Studio.

## Rendimiento y memoria

`paint_frame` usa el rectángulo delimitador del clip, no todo el cliente, y mantiene coordenadas lógicas. Límite temporal 4 194 304 píxeles (aprox. 16 MiB con 32 bits, sin retener la superficie). Se conserva fallback a dibujo directo si la asignación falla o se excede el límite. No se usa WS_EX_COMPOSITED, WM_SETREDRAW para congelar toda la ventana, hilos ni temporizadores de redimensionamiento. Este cambio puede aumentar el pico de memoria temporal en un repintado muy grande frente a v0.8.36; no afirma consumo medido.

## Validaciones realizadas en este entorno

- 25/25 ejecutables de pruebas portátiles C++17 compilados con GCC y ejecutados con aserciones habilitadas.
- Comparación independiente de las secuencias completas de primitivas del trazado original v0.8.36 y v0.8.37: idénticas para los 13 OSD históricos.
- Inventario de fuentes y manifiestos: 32 fuentes de producción, 25 pruebas portátiles C++ y 18 Win32, sin entradas duplicadas o faltantes.
- El entorno no dispone de CMake, MSVC ni Windows. No se ejecutaron las 3 pruebas de scripts CMake ni las pruebas Win32 originales/ampliadas; tampoco se compiló GDIStudio.exe. No se midió parpadeo, CPU, RAM ni objetos GDI/USER en ejecución nativa.
- Añadidas pruebas portátiles de IDs, textos/métricas, batería inválida y geometría de Despl. Ampliadas pruebas Win32 de pintura por regiones no originarias, agrupación de hijos y los 19 OSD en ambos temas; Studio smoke simula WM_ENTERSIZEMOVE, varios cambios de tamaño, WM_EXITSIZEMOVE y comprueba los rectángulos en cada paso. La prueba desktop se incluye también en el build rápido.

## Validar en Windows

1. Arrastrar cada lateral y esquina en tema claro y oscuro; comprobar que el contenido responde mientras se arrastra y que no hay destellos. Cruzar el umbral de navegación compacta/lateral; maximizar/restaurar; revisar ventana de prueba.
2. Seleccionar «OSD y bandeja»: verificar los 19 estados en ambos temas y pulsar Mostrar OSD. Comprobar nombres, valores, contorno, iconos originales, Bloq Despl y OSD genérico de texto.
3. Revalidar sliders, progreso y notificación apilada ya aprobados (el pintor por regiones es compartido).
4. Ejecutar build.yml y audit.yml; medir recursos si procede. Los estados físicos de teclado/batería/ALS se conectarán cuando se migren las aplicaciones; esta versión no implementa detección de hardware.

Estado: puntos 47, 67, 68 aplicados en fuentes; cierre sujeto a compilación y validación visual Windows.
