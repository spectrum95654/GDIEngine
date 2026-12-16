# v0.8.20 — Composición de esquinas

Los puntos 335–340 corrigen la separación entre el fondo exterior y el relleno del control. El ComboBox usaba un fondo blanco que no coincidía con el gris del host de Studio. `paint_rounded_frame` centraliza la composición de fondo, borde y cara y conserva el suavizado localizado de cuatro esquinas. Botones, paneles, tarjetas, campos y otros controles migran a esta ruta.

Para contenedores de color sólido personalizado, `set_container_background(hwnd, color)` declara el color que el host realmente pinta; `CLR_INVALID` retira la declaración. El hijo busca la declaración más cercana, sin confundir el dueño de un popup con su padre. No hay registro global ni búfer permanente. La declaración no pinta el contenedor por sí sola. Fondos no uniformes requieren una estrategia de composición distinta; no se afirma que estén soportados.

Se conserva la paleta general (el rediseño cromático queda separado). Las pruebas Win32 incorporan comprobaciones de píxeles a 96/120/144/192 DPI, fondos claros y oscuros, herencia y WM_PRINTCLIENT del ComboBox. Pendientes: ejecución MSVC, verificación visual, y auditoría de componentes no migrados.
