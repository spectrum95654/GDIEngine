# GDIEngine v0.8.47

14 iconos nuevos; 200 entradas en las tres familias (212 contando acciones semánticas).

| Identificador | Categoría | Etiqueta |
|---|---|---|
| `Glyph::WifiOff` | Connectivity | Wi-Fi desactivado |
| `Glyph::BluetoothOff` | Connectivity | Bluetooth desactivado |
| `Glyph::Taskbar` | Navigation | Barra de tareas visible |
| `Glyph::TaskbarHide` | Navigation | Ocultar barra de tareas |
| `Glyph::Airplane` | Connectivity | Modo avión |
| `Glyph::EthernetOff` | Connectivity | Red Ethernet desconectada |
| `Glyph::MonitorOff` | Peripherals | Pantalla apagada |
| `Glyph::DualMonitor` | Peripherals | Varias pantallas |
| `Glyph::Screenshot` | Actions | Captura de pantalla |
| `Glyph::CameraOff` | Peripherals | Cámara desactivada |
| `Glyph::Bell` | States | Notificaciones |
| `Glyph::BellOff` | States | No molestar |
| `Glyph::Pin` | Actions | Fijar ventana |
| `Glyph::PinOff` | Actions | Desfijar ventana |

Se conserva la geometría previa, los identificadores 0–112, la cuadrícula de 24 unidades, el trazo uniforme de 1/20 del tamaño, los extremos y uniones redondeados, el supersampling 4× y la caché existente. Las variantes desactivadas reutilizan sus siluetas. Los nuevos identificadores se pueden seleccionar individualmente con `GDI_ENGINE_BASIC_GLYPHS`. `Count` pasa a 127; recompilar consumidores.

Pruebas Win32 ampliadas: tamaños 14–92, claro/oscuro, diferenciación de pares y caché. Ejecución nativa pendiente.
