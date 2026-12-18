# GDIEngine v0.8.46 — Ampliación del catálogo

76 nuevas entradas básicas (113 básicas, 198 entradas totales contando las familias existentes y las acciones). Los valores anteriores de Glyph se mantienen; Count se actualiza. Geometría GDI de 24 unidades, mismo trazo uniforme, caché y selección individual CMake. Sin cambios de grosor, dependencias ni motor de renderizado.

| Identificador | Categoría | Etiqueta |
|---|---|---|
| `Glyph::Crosshair` | Peripherals | Mira DPI |
| `Glyph::LiftOff` | Peripherals | Distancia de despegue |
| `Glyph::Radio` | Connectivity | Radiofrecuencia |
| `Glyph::Layers` | Navigation | Capas |
| `Glyph::Palette` | Actions | Paleta |
| `Glyph::Eraser` | Actions | Borrador |
| `Glyph::Undo` | Actions | Deshacer |
| `Glyph::Redo` | Actions | Rehacer |
| `Glyph::Film` | Peripherals | Fotogramas |
| `Glyph::Record` | Actions | Grabar |
| `Glyph::Play` | Actions | Reproducir |
| `Glyph::Power` | Actions | Encendido |
| `Glyph::ChevronLeft` | Navigation | Anterior |
| `Glyph::ChevronRight` | Navigation | Siguiente |
| `Glyph::ArrowUp` | Navigation | Subir |
| `Glyph::ArrowDown` | Navigation | Bajar |
| `Glyph::Volume` | Peripherals | Volumen |
| `Glyph::VolumeMute` | Peripherals | Silenciar volumen |
| `Glyph::Microphone` | Peripherals | Micrófono |
| `Glyph::MicrophoneMute` | Peripherals | Silenciar micrófono |
| `Glyph::PreviousTrack` | Actions | Pista anterior |
| `Glyph::NextTrack` | Actions | Pista siguiente |
| `Glyph::Image` | Navigation | Imagen |
| `Glyph::Gamepad` | Peripherals | Mando |
| `Glyph::RotateRight` | Actions | Girar derecha |
| `Glyph::FlipHorizontal` | Actions | Voltear horizontal |
| `Glyph::FlipVertical` | Actions | Voltear vertical |
| `Glyph::Crop` | Actions | Recortar |
| `Glyph::SSD` | Hardware | Unidad SSD |
| `Glyph::Server` | Hardware | Servidor |
| `Glyph::Printer` | Peripherals | Impresora |
| `Glyph::Headphones` | Peripherals | Auriculares |
| `Glyph::Camera` | Peripherals | Cámara |
| `Glyph::Webcam` | Peripherals | Cámara web |
| `Glyph::Smartphone` | Peripherals | Teléfono |
| `Glyph::MemoryCard` | Hardware | Tarjeta de memoria |
| `Glyph::Shield` | States | Escudo |
| `Glyph::ShieldCheck` | States | Protección verificada |
| `Glyph::ShieldAlert` | States | Alerta de seguridad |
| `Glyph::Package` | Navigation | Paquete |
| `Glyph::PackageCheck` | States | Paquete verificado |
| `Glyph::User` | Peripherals | Usuario |
| `Glyph::Users` | Peripherals | Usuarios |
| `Glyph::Wrench` | Actions | Herramienta |
| `Glyph::Brush` | Actions | Brocha |
| `Glyph::Eyedropper` | Actions | Cuentagotas |
| `Glyph::Fill` | Actions | Rellenar |
| `Glyph::Rectangle` | Actions | Rectángulo |
| `Glyph::Ellipse` | Actions | Elipse |
| `Glyph::Text` | Actions | Texto |
| `Glyph::Move` | Actions | Mover |
| `Glyph::Selection` | Actions | Selección |
| `Glyph::Home` | Navigation | Inicio |
| `Glyph::Menu` | Navigation | Menú |
| `Glyph::More` | Navigation | Más opciones |
| `Glyph::Grid` | Navigation | Cuadrícula |
| `Glyph::List` | Navigation | Lista |
| `Glyph::Maximize` | Navigation | Maximizar |
| `Glyph::Minimize` | Navigation | Minimizar |
| `Glyph::ExternalLink` | Navigation | Enlace externo |
| `Glyph::GitBranch` | Navigation | Rama Git |
| `Glyph::GitCommit` | Navigation | Commit Git |
| `Glyph::GitMerge` | Navigation | Fusionar Git |
| `Glyph::PullRequest` | Navigation | Pull request |
| `Glyph::Code` | Navigation | Código |
| `Glyph::Bug` | States | Error de código |
| `Glyph::Tag` | Navigation | Etiqueta |
| `Glyph::Archive` | Navigation | Archivo comprimido |
| `Glyph::Humidity` | Hardware | Humedad |
| `Glyph::Wind` | Hardware | Viento |
| `Glyph::Rain` | Hardware | Lluvia |
| `Glyph::Compass` | Hardware | Brújula |
| `Glyph::Gauge` | Charts | Medidor |
| `Glyph::Satellite` | Connectivity | Satélite |
| `Glyph::Database` | Hardware | Base de datos |
| `Glyph::Globe` | Connectivity | Globo |

Las variantes pequeñas de micrófono son propias de la familia Basic: no sustituyen el OSD especializado. SSD y Drive distinguen almacenamiento sólido y disco. Play, Record y Rectangle se distinguen de Stop y las casillas de selección.

## Studio y validación

- Catálogo y selector de botones actualizados. Comparación de 14, 16, 18, 20, 24, 32, 40 y 48 px. Filtro por etiqueta o identificador C++ dentro de la categoría seleccionada; clic en icono y Copiar ID. Estados normal, seleccionado y deshabilitado.
- Se mantiene `uniform_icon_scale=20`: grosor nominal de salida `tamaño / 20` para la familia Basic, con los mismos remates y uniones redondeados. Sin cambios en los iconos anteriores, el OSD ni los componentes de rasterización.
- Pruebas Win32 del catálogo ampliadas a 14 y 18 px; visibilidad, contraste, límites y recursos GDI. La auditoría selectiva incorpora tres nuevos iconos.
- Benchmark Studio conserva las mediciones anteriores y añade recorridos `catalog_37` y `catalog_113` con CPU, memoria, GDI y USER. Las mediciones son comparativas dentro de la misma compilación, no una medición de dos binarios de diferentes versiones.
- Validación ejecutada: 28 pruebas portables (CMake/CTest) en Linux. El renderizado GDI, la compilación MSVC y las cifras de memoria/tamaño de PE requieren Windows; no se certifican aquí.
