# GDIEngine v0.9.9 — Catálogo visible, contenedores y temas

Base exacta: GDIEngine v0.9.8. Esta versión responde a la falta de cambios visibles: GDIStudio abre en **Catálogo completo** y conserva las secciones originales. No se elimina ninguna página anterior.

## Qué se puede probar

- Catálogo completo: 70 tipos, diez categorías visibles, siete controles reales por categoría, sin crear los 70 HWND de muestra a la vez. Empieza en Contenedores y fechas. El slider de muestra actualiza los controles compatibles y las gráficas pintadas sin recrearlos; los demás se operan directamente. Medición de 20 ciclos del grupo, con recuentos GDI/USER, bajo demanda. No es un benchmark de rendimiento de aplicación residente.
- Contenedores y fechas: CheckBox redondeado (API existente); GroupBox, SplitPanel, ScrollPanel y Accordion (composición de GDIEngine); calendario mensual nativo con teclado, límites 1900–2100; DateRange con dos DatePicker reutilizables. El modelo de contenedor ofrece HWND de contenido a aplicaciones C++ mediante `studio_container_content`; el diseñador aún no permite jerarquía arbitraria padre/hijo y las muestras exportadas contienen contenido de demostración.
- Diseñador: seis accesos directos, Selección, Alinear, Anclajes, Plantillas, Icono y Exportar proyecto C++; controles en paleta y galería comparten la misma fábrica. El viewport recorta y desplaza el lienzo completo en ambos ejes, a resolución nativa, sin escalar un bitmap ni perder el contenido de los diseños grandes. El zoom independiente de DPI no se implementó.
- Editor de temas: ocho colores semánticos mediante el selector de color existente; bases clara/oscura; botón para quitar la paleta personalizada; guardado y apertura de `.gditheme` (texto con ocho colores RGB); copia de C++ con `set_window_palette`; muestra real de botón, switch, slider y progreso. La paleta personalizada se aplica al ámbito de ventana del motor y prevalece sobre los colores predeterminados hasta quitarla o escoger otra base. Las preferencias de alto contraste de Windows prevalecen. El archivo de tema es independiente del documento `.gdid` y no se exporta automáticamente con el proyecto.
- Rendimiento: inventario actualizado a 18 secciones y prueba de estrés ampliada a las nuevas páginas. Se mantiene el benchmark y auditoría existentes.

## Compatibilidad

Los identificadores 0–62 de los componentes no cambian; los siete nuevos ocupan 63–69. El formato de documento 2 se conserva, y el lector acepta documentos anteriores. Las versiones antiguas no reconocen los nuevos tipos. No se alteran las API de renderizado, la composición SSE2, los presupuestos DIB, BitBlt ni la arquitectura de módulos estáticos. No se añaden nuevos módulos compilados ni dependencias externas; los adaptadores adicionales se incluyen solo donde se utilizan.

## Validación y límites

Se ejecutaron las pruebas portables locales. Las pruebas Win32 se ampliaron para los 70 tipos, calendario, rango, contenedor desplazable y recorrido de la galería en ambos temas. `--smoke` comprueba además que el lienzo grande conserva su tamaño y se desplaza. No se han ejecutado las pruebas Win32 ni se ha compilado con MSVC en este entorno. No se garantiza todavía la eliminación de parpadeos ni una mejora de consumo medida. La implementación no completa los 52 requisitos: consulte la auditoría actualizada.
