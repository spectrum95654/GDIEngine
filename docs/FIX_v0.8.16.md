# v0.8.16 — Repintado durante arrastre

El valor del TrackBar se actualizaba con TBM_SETPOS(FALSE), mientras el pintor consultaba la geometría del indicador nativo. Esa geometría puede quedar desactualizada hasta el repintado nativo. El indicador horizontal ahora se calcula con slider_offset a partir del valor y el canal, inverso de la transformación del ratón. Se conserva el búfer existente y se ejecuta UpdateWindow antes de notificar al padre, únicamente cuando cambia el valor durante arrastre. El slider doble también repinta antes de notificar. No hay temporizadores, nuevos búferes persistentes ni dependencias.

Se añade una prueba Win32 de captura, movimiento, valor y consumo de la región de actualización antes de soltar el ratón. Pendiente ejecutar MSVC/Win32 y confirmar visualmente. El ajuste de encabezado y antialiasing de gráficas permanecen pendientes.
