# Auditoría GDIEngine v0.8.40

Base: código fuente local v0.8.39 (última revisión preparada de GDIEngine; corrección RPC/COM C2187). No se modificó PredatorNative.

| Punto | Estado en v0.8.39 | Acción en v0.8.40 |
|---|---|---|
| Switch | Control nativo 42 × 22; pintor directo ajustado al rectángulo completo de la aplicación. | Métrica común 40 × 20, geometría única y pintor nativo con doble búfer. |
| Menús | Combo 26 y acciones 28 DIP; multiselección y submenús ya comparten el modelo de acciones. | Una fila de 20 DIP compartida, sin alterar tamaño del ancla ni bordes. |
| Glifos | GPU y Térmico empleaban trazo 2/24, frente a 2/40 de muchos iconos grandes. Máximo dividía la superficie por mitades. | Trazo 1/24 desde 24 px físicos, manteniendo 2/24 en tamaños menores; mismo trazado. Ventilador de Máximo ocupa 3/5 del ancho. Requiere revisión óptica en GDIStudio. |
| Cabecera | 28 DIP, fondo común, sin línea, botones personalizables; no había slot no interactivo para avisos. | Nuevo estado opcional reutilizando NoticeKind, notice_ink y notice_icon. Sin HWND extra ni polling. |
| Selector RGB | ColorPickerDock::Left y sincronización HSV/RGB/HEX ya existentes. Open() siempre cierra el selector previo. En PredatorNative 0.5.92, choose_color() invoca close_picker(parent) al cambiar de zona. | update_color() optativo; conserva HWND, callback y posición. Demostración en Studio. El cambio de lógica de PredatorNative se hará en su repositorio. |
| Registro instalador | create_log_view, LogRecord, selección múltiple, Ctrl+C, grid y scroll ya existen. | Sin duplicación ni cambio. Se reutilizarán al diseñar el instalador de PredatorNative. |
| Progreso | create_progress, set_progress, FloatingNotice con invalidación localizada y paint_frame. | Sin cambios. |
| Fuentes y temas | Segoe UI Regular 12 DIP, títulos 14, valor 22; temas y estados interactivos ya unificados. | Sin cambios. |
| Redimensionamiento manual | LiveLayoutScope, ChildLayoutBatch, paint_frame con región sucia; Studio ya los integra. | Sin reescritura genérica: requiere reproducción visual en Windows. No se afirma eliminación del parpadeo residual. |
| Térmico integrado en Refrigeración | El motor contiene los glifos y módulos originales. | No se elimina el glifo Térmico ni se renombran índices; la navegación pertenece a PredatorNative. |
| Controles, instalador, settings y lectura de sensores | Son funciones de la aplicación; motor gráfico independiente del hardware. | Sin cambios en PredatorNative ni en rutas de configuración. |

## APIs de integración

```cpp
header.set_status(gdi_engine::NoticeKind::Success, L"Perfil aplicado");
header.set_status(gdi_engine::NoticeKind::Info, nullptr); // quitar
// Tras seleccionar otra zona en la aplicación, con el popup ya abierto:
picker.update_color({r, g, b});
```

El llamador debe cambiar primero el destino lógico que utilizará el callback de aceptación. No se añade autoaplicación ni escritura de hardware al retarget.

## Verificación local

- 25/25 pruebas independientes C++17 compiladas y ejecutadas con GCC y aserciones activas.
- Se añadieron pruebas de switches (dimensiones y pintura), alturas de fila y hit-test, prioridad de botones del encabezado con estado opcional, reutilización del HWND y callback del selector.
- Las pruebas Win32, compilación MSVC y comprobación visual de los trazos/fluidez/colores de los dos temas quedan pendientes del CI y del equipo Windows x64.
- No se cambiaron workflows, flags SSE2/Release ni dependencias. Sin archivos eliminados.
