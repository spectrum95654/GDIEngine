# Consolidación v0.8.11 — pegado de rangos

Base: v0.8.10. Puntos 281–310 permanecen en reserva.

## Punto 276: implementación
- Ctrl+V en matrices con callback de pegado registrado. API `grid_set_paste`, `grid_paste_text` y `grid_paste_selection`. El destino comienza en la celda activa, no necesariamente la esquina superior de una selección anterior. No se repiten valores automáticamente en un rango.
- TSV rectangular, CRLF/LF/CR, comillas dobles escapadas, tabuladores/saltos de línea entre comillas y celdas vacías. La copia también escapa esos caracteres. Límite: 1 Mi caracteres de entrada, 32 columnas, 32768 celdas, 511 caracteres por celda. Los rangos irregulares y fuera de la matriz se rechazan. El lector de portapapeles comprueba longitud y terminador, y lo cierra antes del callback.
- Prevalidación de metadatos de edición: solo lectura, columna permitida, número fijo y límites, booleano 0/1, opciones exactas. El host debe validar toda la transacción antes de aplicar cualquier cambio: no se invoca el callback de edición individual ni se promete rollback de un host incorrecto.
- Studio registra un callback transaccional para su matriz de cuatro filas; rechaza etiquetas y valores fuera de rango antes de escribir. Después del éxito se selecciona el rectángulo pegado. No se crea ningún HWND adicional ni se añade temporizador o dependencia externa.

## Validación
GCC Release y Debug UBSan: 21/21 en cada configuración. Nuevas pruebas portables de formato, escape, límites y entradas inválidas. Se añaden casos Win32 de protección, pegado y rango seleccionado, no ejecutados aquí (sin MSVC/SDK). Pendiente comprobar Excel y portapapeles real, aspecto y ghosting en Windows.

## Resto del alcance aprobado
No se implementan todavía celdas combinadas, columnas congeladas, nuevos renderizadores de celda, migración completa de botones, paneles compuestos, apilamiento de notificaciones ni auditorías visuales/recursos. No se añade el diseñador visual ni otras propuestas 281–310. No se eliminan archivos.
