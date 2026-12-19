# Diseñador visual de interfaces — GDIStudio v0.9.0

Abrir GDIStudio y seleccionar **Diseñador visual**. La página incluye una colección de componentes a la izquierda, lienzo central, propiedades y un panel de estado. Todo usa HWND reales y las funciones de creación del motor, no una simulación HTML.

## Operaciones

- Pulsar un componente para insertarlo o arrastrarlo desde la colección y soltarlo sobre el lienzo.
- Seleccionarlo con el ratón o el selector de componentes. Arrastrar el cuerpo para moverlo; usar la esquina inferior derecha para cambiar ancho/alto. Ajuste a una cuadrícula de 4 DIP.
- Modificar texto, X, Y, ancho, alto y valor (0–100), y pulsar **Aplicar propiedades**. El documento valida límites y dimensiones mínimas.
- Eliminar, deshacer/rehacer (hasta 64 instantáneas), crear documento nuevo. En el lienzo, las flechas desplazan el componente y Supr lo elimina.
- Activar **Vista real** para interactuar con los controles sin cambiar el documento. Volver a edición restaura los valores de diseño.
- Activar/desactivar límites. Arrastrar las divisiones entre paneles para cambiar su tamaño. El menú **Paneles** permite intercambiar laterales, ocultar/mostrar paneles y restaurar tamaños.
- **Guardar / Abrir** usa un formato `.gdid` de texto UTF-8 versionado con el modelo y la distribución de paneles. **C++ archivo / Copiar C++** exporta una función `build_interface(HWND parent, HFONT font=nullptr)`.

## Colección inicial (14 tipos)

Button, Toggle, Slider, Input, Progress, Label, Segmented, Radio, Dropdown, RangeSlider, Navigation, MultiSelect, Shortcut y SearchInput.

El código generado crea los mismos tipos usando la API del motor y `scale()` con el DPI del padre. El proyecto consumidor debe enlazar los módulos de los controles que utilice. Para los selectores, las opciones iniciales se generan a partir del texto del nodo y dos opciones de ejemplo; los valores y eventos finales los configura el desarrollador.

## Alcance de esta versión

El diseñador es una primera implementación de edición de interfaces con posiciones DIP, no un IDE de C++ completo. Exporta la creación y ubicación de los controles, no la lógica de negocio ni los manejadores de eventos de la aplicación. La distribución de paneles tiene cuatro espacios (laterales, centro e inferior), no ventanas flotantes arbitrarias. El lienzo tiene un tamaño lógico inicial de 480 × 340 DIP; los documentos importados mayores pueden quedar recortados por el viewport. Las propiedades y los 14 tipos pueden ampliarse posteriormente sin enlazar el diseñador a consumidores.

El archivo de diseño contiene datos de interfaz, no código ejecutable. La carga valida la versión, tamaño, número de componentes, IDs, tipos, coordenadas, textos y valores antes de reemplazar el modelo. La exportación escapa literales C++ y usa UTF-8.

El renderizado, los diálogos de archivos y la interacción real requieren comprobarse en Windows/MSVC. Las pruebas portátiles cubren el modelo, no los mensajes Win32 de arrastre.
