# LedoGDIEngine v0.8.5 — primera consolidación

Base: v0.8.4. Esta entrega no declara completados los 100 pendientes acumulados. El catálogo conserva 13 páginas, 23 módulos opcionales y 122 iconos. Studio sigue siendo un solo ejecutable x64, opcional; sin hardware real, sin DLL propias y con runtime estático.

## Cambios entregados
- API de botón semántico configurable (texto, icono, rol), encaminamiento de dibujo en la biblioteca. Sustitución de los botones clásicos de demostración y prueba de humo que detecta botones BS_PUSHBUTTON/BS_DEFPUSHBUTTON sin estilo. Los botones de tarjetas, zonas RGB y navegación conservan sus pintores del motor. Switches con presentación GDI por defecto.
- Métricas visuales comunes y geometría de matriz de formularios con celdas de ancho múltiple. Demostración de matriz CPU de ocho filas, campos numéricos con stepper, selectores, restablecimiento, aplicación simulada y validación. Se conserva la cuadrícula virtualizada independiente.
- Editor de curvas con marcadores de telemetría copiados, edición conmutable y canales AUTO; iconos CPU/GPU. Se conserva el histórico como página independiente.
- Selector de color modal y panel no modal acoplable izquierda/derecha, seguimiento de ventana propietaria, un solo encabezado opcional. RGB con control de brillo visual, selección sobre teclado, entradas HEX y muestras de color; valores exclusivamente simulados.
- Catálogo de controles usa la cuadrícula GDI para tabla y multiselección. Demostración de listas originales con interacción de selección y expansión por clic, contador y detalles. No es todavía un control de lista compuesto independiente completamente equivalente a WUHideNative.
- Diagnóstico bajo demanda: memoria privada/working set, GDI/USER, estrés de creación/destrucción de páginas, benchmark e inventario básico. No añade monitorización continua.
- Desplegable de selección, menú de acciones, submenús en cascada y selección múltiple comparten geometría y contorno de popup redondeado. Se dibuja el borde siguiendo la misma región de recorte; se conservan navegación y selección existentes. El check de acción/selección comparte trazado. Casillas en grid, lista y menú múltiple usan el mismo rasterizador redondeado; la selección circular de WUHideNative se mantiene como variante, y la selección parcial usa una raya. El check sin casilla indica selección única. Pruebas Win32 comprueban las cuatro esquinas del popup, incluido un submenú y un desplegable sin scrollbar.
- Se mantiene el artefacto de distribución de Studio con solo LedoGDIStudio.exe.

## Pendientes abiertos (no se declaran resueltos)
- Auditoría completa de los 100 puntos: revisión visual en Windows de cada control, geometría, comportamiento, foco, DPI real y temas, variantes accesibles y todas las API; inspector interactivo de propiedades/DPI y cobertura exhaustiva por símbolo.
- Composición autónoma completa del editor térmico (barra original compacta, intervalos, curvas/historial, configuración), matriz de energía y panel RGB con efectos/destinos y todas sus reglas configurables. Las demostraciones actuales reutilizan controles individuales; falta extraer todas las composiciones al motor y comprobar fidelidad con PredatorNative.
- Lista completa reutilizable con altura variable, desplazamiento al expandir, datos extensos y pie/acciones, cobertura de filtros y detalles; comparación con WUHideNative.
- Históricos: pausa/reanudación de muestras, escala automática, selección de series, huecos, conservación de historial entre vistas y API de composición, según la hoja de ruta.
- Auditoría de repintados, asignaciones y duplicidades; medir consumo en Windows; documentación y ejemplos exhaustivos de enlace selectivo. Los controles de texto nativos estilizados conservan edición, teclado y notificaciones Win32.

## Validación
Pruebas portables de geometría/modelos: Release y Debug UBSan. Las nuevas rutas Win32 requieren MSVC y ejecución de CTest, además de verificación visual. El entorno de edición no tiene Windows SDK/MSVC; no se afirma compilación Windows verificada.
