# v0.8.6 — auditoría de controles de Studio

Base v0.8.5: MSVC Release 39/40, falla studio_smoke sin diagnóstico. La auditoría confundía BUTTON/BS_PUSHBUTTON con dibujo nativo: rango, segmento, split, toolbar y steppers interceptan WM_PAINT y WM_PRINTCLIENT con GDI. Ahora se comprueba la presencia efectiva de sus subclasses, no etiquetas ni IDs. Se siguen rechazando botones push sin personalizar. Se auditan descendientes de la ventana principal por página y tema, y la ventana de encabezado. Se emiten diagnósticos de sección, fase, ID, estilo, texto y errores de creación. Casos de regresión positivos y un BUTTON clásico oculto como caso negativo, no visible en Studio.

Sin cambios de renderizado, runtime, módulos ni distribución portable. La causa exacta del fallo de CI requiere repetir MSVC/CTest. Los demás pendientes permanecen en CONSOLIDACION_v0.8.5.md.
