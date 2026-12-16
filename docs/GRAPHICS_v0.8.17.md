# v0.8.17 — Trazos suavizados, encabezado compacto y USB

- 311–312: `SmoothStroke` usa cápsulas de cobertura y unión por cobertura máxima, evitando sobremezcla en las uniones de una misma serie.
- 313: coordenadas de punto en double; curvas con ambos ejes fraccionarios, históricos y sparklines con eje vertical fraccionario y reducción horizontal por columna de píxeles.
- 314–315: integración en temperature_chart, series_chart, sparkline y draw_thermal_curves. La cuadrícula y los datos de las curvas no cambian.
- 316: marcadores rellenos y de previsualización suavizados, conservando colores y estados.
- 317: StrokeStyle permite ancho lógico y activar/desactivar suavizado; valores predeterminados conservan la distinción de curva activa e inactiva. El editor integrado conserva esos valores predeterminados.
- 318: superficie temporal de resolución real, recortada al área visible, de hasta 4 MiB por trazo; sin caché persistente, sin temporizadores. Si el área excede el límite o no se puede reservar la superficie, se utiliza GDI tradicional. No se han medido RAM/CPU en Windows.
- Encabezado: altura 32, logo 30, botones 28x26, iconos 16, radio 6, separación 2, margen vertical 3 a 96 DPI.
- USB: tridente de ramas separadas, círculo y cuadrado laterales, flecha superior y terminal inferior. Pendiente de comprobación óptica a 16/20 px en Windows.
- Se conserva sin cambios el arreglo de sliders de v0.8.16.
- Se incorpora la biblioteca de sistema msimg32 para chart/curve (AlphaBlend); no se distribuyen DLL adicionales.
- Validación: pruebas portables de cobertura y geometría; prueba Win32 de mezcla, huecos y balance de objetos GDI preparada, no ejecutada aquí.
