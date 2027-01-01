# Historial de cambios

## 0.9.36
- Gráficos de curvas e historial térmico: más área de dibujo (margen superior 24 e inferior 22 en lugar de 35 y 25).

## 0.9.35
- Editor de curvas: escala de porcentaje cada 20 %.
- Gráficos de curvas e historial térmico: márgenes laterales más estrechos (38 y 18 en lugar de 48 y 24).

## 0.9.34
- `set_dropdown_item_tone`: color semántico por opción en el desplegable (icono, borde y relleno suave).

## 0.9.33
- Cinco glifos Predator de nivel (`LevelLowest` a `LevelHighest`): flechas hacia abajo, igual y hacia arriba.

## 0.9.32
- El desplegable redondeado admite un icono por opción con `set_dropdown_item_icon`, visible en la lista y en el control cerrado. Sin iconos se ve igual que antes.

## 0.9.31
- `temperature_chart` admite un mínimo de escala opcional (20 por defecto).

## 0.9.30
- Sincroniza la versión del recurso GDIStudio y la documentación con la rama `main`.
- Corrige los saltos de línea del resumen de las nuevas APIs ShellIcon y OSD de batería.

## 0.9.29
- Añade `GDIShellIcon.hpp` con `ShellIcon::load_file`, `load_type`, `get` y `draw`, encapsulando la obtención de iconos del Shell y la propiedad de `HICON`.
- Amplía `paint_osd` y `TextToast` para admitir un subtítulo de origen en el OSD de batería, manteniendo dibujo y geometría dentro de GDIEngine.
- Declara `shell32` como dependencia pública para la API de iconos del Shell.

## 0.9.28
- Añade `PaintCanvas::frame` para superficies con fondo anfitrión, cara y borde, con geometría DIP y escalado DPI.
- La tarjeta Sistema de PredatorNative reutiliza esta primitiva gráfica genérica.


## 0.9.27
- Añade `GDICanvas.hpp`, un lienzo de dibujo genérico para coordenadas DIP, escalado DPI, texto, filas, barras, recuadros y encabezados con iconos.
- Extrae las primitivas gráficas del lienzo del panel Rendimiento de PredatorNative; no incorpora muestreo, datos ni reglas térmicas.


## 0.9.26
- Renombra la variable local que identifica la entrada más antigua de la caché de iconos (`oldest_entry` → `oldest_cache_entry`) para hacer explícita su función y mantener la prevención de C4459.
- Sin cambios en la política de caché ni en el comportamiento de renderizado.

## 0.9.25
- Renombra la variable local de selección de la entrada más antigua de la caché de iconos (`result` → `oldest_entry`) para evitar C4459 cuando el consumidor declara un símbolo global homónimo.
- Sin cambios en la política de caché ni en el comportamiento de renderizado.

## En desarrollo
- Añade una paleta semántica de hardware (CPU, GPU, memoria, almacenamiento, red, batería, refrigeración, rendimiento y sistema), con superficies y bordes para temas claro/oscuro y fallback de alto contraste.

## 0.9.24
- Añade popup_context_menu_compact: menú contextual más estrecho. Los demás menús no cambian.
- Validación nativa MSVC pendiente.

## 0.9.23
- Formatea el código de src, include y examples con clang-format (.clang-format). Sin cambios de lógica.
- Las herramientas de catálogo y la prueba de iconos toleran el nuevo formato.
- Unifica la versión en CMake, recursos, Studio y proyecto generado.
- Validación nativa MSVC pendiente.

## 0.9.22
- Muestra el host recreado antes de comprobar la región de actualización del encabezado.
- Comprueba texto repetido, invalidación localizada del reloj y eliminación del texto. Sin cambios en el renderizador.
- Validación nativa MSVC pendiente.

## 0.9.21
- Sincroniza el catálogo básico de GDIStudio con NightLight y Leaf; conserva static_assert y el orden del enum.
- Añade una prueba portable de correspondencia del catálogo con sus enumeraciones.

## 0.9.20
- Corrige el acceso a los miembros de texto derecho en WM_NCDESTROY (MSVC C2228/C2597).
- Elimina la advertencia C4457 en GlyphCanvas sin cambiar la rasterización.
- Prueba nativa del ciclo destrucción/recreación del encabezado con texto derecho.

## 0.9.19
- Iconos NightLight y Leaf con el trazo uniforme Basic existente.
- Texto opcional a la derecha del encabezado, independiente del estado central.

## 0.9.18
- Estado de valores de solo lectura (dinámico/predefinido/neutro), compartiendo el pintor de badges y respetando alto contraste.
- Fila genérica slider/acción/icono/etiqueta/valor, con geometría portable y controles existentes; popup Acerca de parametrizable.
- Setters Win32 sin cambios redundantes, propiedad de HICON y reconciliación de filas por identidad; sin nuevos temporizadores ni backend.
- Conserva tarjetas, etiquetas y adaptadores existentes; migración de consumidores documentada, no realizada en esta versión.

## 0.9.17
- Unifica el área de trazado y la leyenda de curvas térmicas e historial a través de `thermal_chart_layout` y `thermal_legend_cell`. Márgenes DIP izquierda 48, superior 35, derecha 24, inferior 25.
- Leyenda horizontal, líneas de temperatura dentro de la cuadrícula, trazos de 2 DIP en ambas curvas por defecto; mantiene selección mediante puntos y conserva la composición SSE2/DIB/BitBlt.
- Pruebas portátiles de geometría para cuatro DPI. Validación visual Win32 pendiente.

## 0.9.16
- Adaptadores Win32, etiquetas con icono, switches de estado externo y selectores compactos; DIBSection reutilizable, BitBlt y pintores SSE2 existentes.
- Editor térmico: vista alternativa de solo lectura y previsualización de marcadores en vivo.
- Paletas, métricas de fuente, tarjeta de inventario y tile Controles; catálogo y Studio actualizados.

## 0.9.15

- Botón de acción con indicador secundario opcional y geometría compartida, sin duplicar iconos. Adaptador de la familia Predator para las presentaciones del motor.
- Diálogo modal autónomo para errores de inicio sin ventana principal; conserva el contrato del diálogo con propietario.
- Studio, catálogo HTML/MHTML/JSON y pruebas actualizados. Se conserva GDI + SSE2 + DIBSection reutilizable + BitBlt. Ver [alcance](docs/MIGRACION_PREDATOR_v0.9.15.md).

## 0.9.14

- Asistencia visual: reconocimiento ampliado a patrones reales de PredatorNative, EliteHotkeys y AJ159APEXControl (miembros, funciones auxiliares, lambdas de layout y geometrías declarativas).
- Campos calculados o predeterminados protegidos; muestras de bucles canónicos de solo lectura; diagnósticos por línea y elección inicial del grupo con más campos editables.
- Pruebas de regresión y documentación actualizada. Ver [auditoría](docs/AUDITORIA_v0.9.14_IMPORTACION.md).

## 0.9.13

- Asistencia visual de un CPP/HPP individual en GDIStudio: modelo de rangos literales, selección múltiple, movimiento/redimensionamiento, alineación, historial, comparación visual, métricas y simulación DPI.
- Paleta de búsqueda de 70 tipos y acceso a galerías nativas, incluido Predator y las cuatro familias de iconos.
- Guardado diferencial con revisión y detección de cambios externos; salida C++ en la misma extensión.
- Referencia actualizada. Alcance y validación: [auditoría](docs/AUDITORIA_v0.9.13_PENDIENTES.md).

## 0.9.12

- Arquitectura raster obligatoria GDI, SSE2, DIBSection reutilizable y BitBlt; reemplazo de transferencias alternativas y auditoría automatizada de producción.
- Composición SSE2 de capas, trazos e iconos nuevos; superficies de trabajo reutilizables y liberación de caché compartida al cerrar la última ventana registrada.
- Índices inversos eficientes en Grid proyectado y pruebas de 100 000 filas.
- Zoom de lienzo 50–200 %, proyectos multiventana y exportación C++ conjunta.
- Iconografía de acciones en Studio y referencia regenerada; README centrado en capacidades.
- 34 pruebas portables aprobadas; consultar [auditoría](docs/AUDITORIA_v0.9.12_PENDIENTES.md) para alcance y validación.

## 0.9.11 — desarrollo

- Catálogo técnico offline HTML/MHTML y JSON: 70 tipos del diseñador, 213 entradas de iconografía, 82 cabeceras y 26 módulos opcionales.
- Referencia contextual de componentes e iconos básicos visibles en el selector de Studio.
- `ProjectedGrid`: adaptador de filtro/grupo y conversión de índices, con preservación de selección simple.
- Registro opt-in de ventanas principales para liberar superficies de pintura al cerrar la última ventana registrada del hilo.
- Ajustes en contenedores vacíos y anclajes de la vista interactiva del diseñador.
- Notificación `GDI_ENGINE_CALENDAR_CHANGED`: 0x7109 en lugar de 0x7107, que colisionaba con el control rotatorio. Recompilar consumidores; reemplazar constantes numéricas por símbolos.
- 32/32 pruebas portables aprobadas. Compilación y ejecución MSVC pendientes. Consultar [auditoría](docs/AUDITORIA_v0.9.11_PENDIENTES.md).

## Versiones anteriores

- [0.9.10](docs/ACTUALIZACION_v0.9.10.md)
- [0.9.9](docs/ACTUALIZACION_v0.9.9.md)
- [0.9.8](docs/ACTUALIZACION_v0.9.8.md)
- [README histórico hasta 0.9.10](docs/history/README_v0.9.10.md)
- [Índice histórico](docs/history/INDEX.md)
