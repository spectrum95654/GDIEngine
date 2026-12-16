# Auditoría estructural v0.8.14

Base: v0.8.13. Se permite romper API de consumidores; se preserva el alcance gráfico y la compilación modular. No se agregan dependencias, servicios, temporizadores ni cachés globales.

| Área | Cambio efectivo | Trabajo restante |
|---|---|---|
| Botones | `paint_button_surface` comparte composición y dibujo para DrawContext, ActionPresentation, lista y encabezado; elimina layout antiguo y wrapper de diálogo | Migrar pestañas, tiles, toolbar y botones compuestos según su comportamiento; comprobar tamaños y foco |
| Tablas | Retira ListView y API create_table/sort_table/create_multi_list; DataGrid es la ruta de tabla/lista reutilizable. Test de widgets usa paneles simples para splitter/expandible; pruebas de grid se conservan | Completar celdas combinadas, congeladas, edición y filas expandibles |
| Sliders | Comparte slider_value_at con RangeValues; evita invalidaciones duplicadas de TBM_SETPOS y set_range_slider sin cambios | Validación de arrastre y teclado; ghosting real |
| Iconos | Comparte ramas Eye/EyeOff y Check/Square sin habilitar iconos no seleccionados | Auditoría visual del resto de familias |
| Temas | theme_for_window centraliza resolución y contraste; pintor común usa paleta suministrada, respeta alto contraste en botones semánticos y cabecera | Consolidar paletas específicas restantes; validar ambos temas |
| DPI | window_dpi común sustituye helpers locales duplicados; grid conserva clamp propio | Validación per-monitor y otras conversiones especializadas |
| Adaptadores | Retira PredatorStyle público y su implementación clásica sin consumidores internos; geometría privada preservada | Separar tiles y RGB de la lógica de aplicación |
| GDI | paint_frame limita BitBlt al clip del destino, sin retener bitmap; elimina SaveDC anidado en botón semántico | Medir CPU/GDI real; evaluar reutilización temporal por control |
| Cabeceras | Retira includes de estilos antiguos y GridModel innecesario en widgets; mueve geometría específica a src | Revisar inclusiones transitivas restantes |
| Studio | Mueve benchmark a examples/studio, actualiza manifiesto; conserva targets separados | Separar inspectores/desarrollo adicional y verificar ejecutable portable |

## Rupturas intencionadas

- `include/LedoGDIPredatorStyle.hpp` deja de ser público y se elimina su implementación de estilo clásico. La geometría utilizada queda en `src/adapters/predator/PredatorGeometry.hpp`.
- `create_table`, `sort_table`, `create_multi_list`, `TableColumn`: usar `create_grid`, `GridColumn`, `grid_set_multiple`, y ordenar datos en el host con `grid_set_sort` como indicador.
- `paint_dialog_button`: usar `paint_action_button` con `ActionPresentation`.
- `action_content` de tres parámetros: usar el overload con `ActionLayout`, altura de texto y opciones de visibilidad.
- Benchmark reubicado; historial de la auditoría anterior reubicado.

## Validación

Release GCC: 21/21 pruebas portables; Debug GCC + UBSan: 21/21. Se amplían pruebas de conversión de slider y se actualizan pruebas de composición. Se añade prueba Win32 de recorte y balance GDI, no ejecutada aquí. MSVC, renderizado real, consumo RAM/CPU, DPI, recursos GDI/USER y enlace Windows requieren ejecución posterior. No se atribuye una mejora cuantitativa del rendimiento sin medirla. Los 310 puntos autorizados siguen vigentes; esta auditoría no implica cierre total.
