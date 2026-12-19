# GDIEngine 0.9.20 — corrección de compilación

- `WindowHeader::proc` es estático: en `WM_NCDESTROY` se limpian `right_text_` y `right_text_logical_width_` mediante la instancia `s`. Corrige C2228 y C2597 del registro MSVC del 19 de diciembre de 2026.
- La variable local de limpieza de `GlyphCanvas` pasa de `y` a `row`, evitando C4457; no cambia el algoritmo ni la geometría de iconos.
- La prueba Win32 del encabezado cubre la destrucción del propietario con texto derecho activo y la reutilización de la misma instancia.
- Sin cambios de API, métricas, grosor de trazo, iconos ni dependencias. Compatible con PredatorNative 0.6.13.
- Validación MSVC y ejecución de la prueba Win32 pendientes en GitHub Actions.
