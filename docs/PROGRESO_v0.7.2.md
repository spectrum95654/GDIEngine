> Documento histórico: identificadores actualizados a la nomenclatura v0.8.0; los resultados y fechas corresponden a su versión original.

# Progreso v0.7.2

- `ProgressModel` portable, `ProgressOptions`, `ProgressShape`, `ProgressMode`, `ProgressStatus`.
- `create_progress` crea un HWND propio (STATIC con subclass), no usa el pintor ni el temporizador interno del PROGRESS_CLASS.
- Barra redondeada y anillo, determinado/indeterminado, porcentaje opcional, normal/éxito/error/pausa. Los estados no alteran el valor; la aplicación decide si éxito implica 100%. En contraste alto se usa la paleta del sistema; la aplicación debe presentar el estado semántico mediante texto si es relevante.
- `set_progress_options`, `get_progress_options`, `progress_animation_active`. Solo hilo UI. El modelo no reserva memoria dinámica. Un temporizador de 50 ms por HWND indeterminado visible, habilitado y normal; se detiene al pausar, finalizar (modo determinado o estado terminal), ocultar, deshabilitar o destruir. Si un ancestro se oculta/minimiza sin notificar al hijo, el siguiente tick detecta el cambio; el siguiente repintado visible reactiva la animación. No hay polling en reposo ni temporizador para los pintores síncronos. Si SetTimer falla, se conserva una representación estática.
- El pintor de barra vive en UI y el de anillo en widgets; ambos comparten modelo y opciones, porcentaje y colores. No se agregan módulos ni bibliotecas.
- Compatibilidad parcial PBM: SETRANGE, SETRANGE32, GETRANGE, SETPOS, GETPOS, DELTAPOS, SETSTEP, GETSTEP, STEPIT, SETSTATE, GETSTATE, SETMARQUEE (cadencia fija). No se garantiza compatibilidad de clase, accesibilidad nativa de PROGRESS_CLASS, mensajes de colores ni todos los detalles de Win32. Éxito se representa por API propia (PBM_GETSTATE devuelve NORMAL). No se pretende compatibilidad ABI.
- Porcentaje se omite en modo indeterminado o si el tamaño es insuficiente. Los controles paint-only no gestionan temporización; el consumidor proporciona la fase si desea animar.
- El catálogo permite cambiar progreso con slider y recorrer los estados de carga. Se añadieron pruebas de modelo y de interacción Win32. Las últimas requieren MSVC/Windows.
- Se conserva provisionalmente el nombre actual hasta recibir la denominación nueva. Se renombrarán también archivos, namespaces, macros, targets, clases, recursos, scripts y referencias; no se exigirán aliases por compatibilidad. No se modifica ningún consumidor en esta entrega.
