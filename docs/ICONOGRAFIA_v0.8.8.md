# Revisión iconográfica v0.8.8

Base: v0.8.7. Alcance: puntos 220–239. Se revisaron estáticamente las 122 entradas del catálogo (37 generales, 56 Predator, 17 de listas y 12 acciones semánticas; algunas comparten geometría, no son 122 diseños únicos). No se cambian identificadores ni selección modular. Los trazados no modificados conservan su diseño original, no se declaran validados visualmente.

## Implementación

- Trazados básicos y acciones: cuadrícula de 24 unidades y trazo geométrico redondeado de 2 unidades (no 1,8: la API GDI usa ancho lógico entero). Familias originales de Predator conservan sus cuadrículas de 32/40/48/64 para no alterar su diseño aprobado.
- Actualizar, Guardar, Papelera e Información comparten geometría donde corresponde. Restaurar se distingue de Actualizar. Los candados comparten cuerpo y se distinguen por la apertura. La GPU se representa como tarjeta, no como CPU.
- GlyphCanvas conserva el sobremuestreo 4×, sin dependencias nuevas. Simplificación geométrica selectiva a 20 px o menos; no se añade una caché global ni un proceso residente.
- Studio: etiquetas en español sin modificar los nombres públicos de API, selección de categoría, cuadrícula de 6 columnas y 4 filas con altura fija, navegación paginada y comparación de 16/20/24/32/40/48 px. La cuadrícula no estira las filas cuando hay pocos resultados.
- Prueba portable: límites de los 13 trazados semánticos, operaciones y paginación de 0 a 122 entradas. Prueba Win32 ampliada: 122 entradas × 7 tamaños × 2 fondos, contraste mínimo, límites de píxeles y balance GDI; máscaras diferenciadas para candados, añadir/quitar, copiar/pegar. Se repite el barrido para comprobar el balance tras inicialización.

## Estado de los puntos

| Puntos | Estado |
|---|---|
| 220, 234–235 | Revisión estática de inventario y correcciones selectivas. Validación semántica/visual manual pendiente. |
| 221–225 | Cuadrícula y trazado de acciones/general conservados y corregidos; familias originales mantienen geometrías. Normalización óptica global pendiente. |
| 226, 230–233, 236–237 | Simplificación selectiva y ajustes de márgenes. Nitidez y alineación exacta de píxel de todo el catálogo aún por comprobar en Windows. |
| 227–229, 238–239 | Catálogo paginado, comparación y traducción implementados en código. Prueba visual y MSVC pendientes. |

Las pruebas portables Release y Debug UBSan pasan 21/21. No se ejecutó el renderizador Win32 ni se evaluó visualmente cada glifo a tamaños reales en este entorno Linux. No se cierran los demás pendientes de la v0.8.7.

## Inventario individual

### Generales (37)

| Identificador | Decisión |
|---|---|
| `System` | Conservar trazado; pendiente prueba visual |
| `Memory` | Conservar trazado; pendiente prueba visual |
| `Graphics` | GPU con dos ventiladores, no chip de CPU |
| `Report` | Simplificación a 20 px o menos |
| `Refresh` | Curva y flecha comunes |
| `Save` | Mismo trazado que Guardar semántico |
| `Search` | Lupa más definida |
| `Filter` | Embudo y salida definidos |
| `Copy` | Dos hojas con separación |
| `Paste` | Portapapeles sin línea superpuesta |
| `Add` | Conservar trazado; pendiente prueba visual |
| `Remove` | Conservar trazado; pendiente prueba visual |
| `Delete` | Papelera común |
| `Edit` | Punta y cuerpo del lápiz |
| `Folder` | Conservar trazado; pendiente prueba visual |
| `FolderOpen` | Margen de seguridad |
| `File` | Conservar trazado; pendiente prueba visual |
| `FileAdd` | Conservar trazado; pendiente prueba visual |
| `Wifi` | Conservar trazado; pendiente prueba visual |
| `Bluetooth` | Conservar trazado; pendiente prueba visual |
| `Ethernet` | Menos contactos a 20 px o menos |
| `Usb` | Conservar trazado; pendiente prueba visual |
| `Drive` | Simplificación a 20 px o menos |
| `Mouse` | Conservar trazado; pendiente prueba visual |
| `BarChart` | Barras abiertas y margen |
| `HistoryChart` | Margen del eje |
| `CurveEditor` | Puntos sólidos y margen |
| `Activity` | Conservar trazado; pendiente prueba visual |
| `Temperature` | Termómetro de contorno continuo |
| `Warning` | Margen de seguridad |
| `Error` | Conservar trazado; pendiente prueba visual |
| `Success` | Conservar trazado; pendiente prueba visual |
| `Pause` | Conservar trazado; pendiente prueba visual |
| `Lock` | Arco dentro de cuadrícula |
| `Unlock` | Apertura clara del arco |
| `Terminal` | Marco y símbolos separados |
| `Tree` | Conservar trazado; pendiente prueba visual |

### PredatorNative (56)

| Identificador | Decisión |
|---|---|
| `ModuleLighting` | Conservar trazado; pendiente prueba visual |
| `ModuleCooling` | Conservar trazado; pendiente prueba visual |
| `ModuleSettings` | Conservar trazado; pendiente prueba visual |
| `ModuleProfiles` | Conservar trazado; pendiente prueba visual |
| `ModuleCpuPower` | Conservar trazado; pendiente prueba visual |
| `CoolingAuto` | Conservar trazado; pendiente prueba visual |
| `CoolingMax` | Composición dentro del área asignada |
| `CoolingManual` | Conservar trazado; pendiente prueba visual |
| `CoolingThermal` | Conservar trazado; pendiente prueba visual |
| `RgbDeviceKeyboard` | Teclas simplificadas a 20 px o menos |
| `RgbDeviceModeButton` | Conservar trazado; pendiente prueba visual |
| `RgbDeviceLid` | Conservar trazado; pendiente prueba visual |
| `RgbLabelDirection` | Conservar trazado; pendiente prueba visual |
| `RgbLabelEffects` | Conservar trazado; pendiente prueba visual |
| `RgbLabelBrightness` | Conservar trazado; pendiente prueba visual |
| `RgbLabelSpeed` | Conservar trazado; pendiente prueba visual |
| `PowerCpu` | Conservar trazado; pendiente prueba visual |
| `PowerCpuBoost` | Conservar trazado; pendiente prueba visual |
| `PowerGpu` | Ventiladores simplificados a 20 px o menos |
| `ActionSave` | Trazado compartido |
| `ActionReset` | Flecha de restauración corregida |
| `ActionCheck` | Conservar trazado; pendiente prueba visual |
| `ActionBattery` | Conservar trazado; pendiente prueba visual |
| `ActionStop` | Conservar trazado; pendiente prueba visual |
| `ActionCancel` | Conservar trazado; pendiente prueba visual |
| `ActionExport` | Conservar trazado; pendiente prueba visual |
| `ActionImport` | Conservar trazado; pendiente prueba visual |
| `ActionRepeat` | Dos direcciones claras |
| `ActionGear` | Conservar trazado; pendiente prueba visual |
| `ActionInfo` | Trazado compartido |
| `ProfileEco` | Conservar trazado; pendiente prueba visual |
| `ProfileSilent` | Conservar trazado; pendiente prueba visual |
| `ProfileBalanced` | Conservar trazado; pendiente prueba visual |
| `ProfilePerformance` | Conservar trazado; pendiente prueba visual |
| `ProfileTurbo` | Conservar trazado; pendiente prueba visual |
| `OsdTurbo` | Conservar trazado; pendiente prueba visual |
| `OsdPerformance` | Conservar trazado; pendiente prueba visual |
| `OsdBalanced` | Conservar trazado; pendiente prueba visual |
| `OsdSilent` | Conservar trazado; pendiente prueba visual |
| `OsdEco` | Conservar trazado; pendiente prueba visual |
| `OsdCapsLocked` | Conservar trazado; pendiente prueba visual |
| `OsdCapsUnlocked` | Conservar trazado; pendiente prueba visual |
| `OsdNumLocked` | Conservar trazado; pendiente prueba visual |
| `OsdNumUnlocked` | Conservar trazado; pendiente prueba visual |
| `OsdMicMuted` | Conservar trazado; pendiente prueba visual |
| `OsdMicActive` | Conservar trazado; pendiente prueba visual |
| `OsdTouchpadDisabled` | Conservar trazado; pendiente prueba visual |
| `OsdTouchpadEnabled` | Conservar trazado; pendiente prueba visual |
| `ExtraEmblem` | Conservar trazado; pendiente prueba visual |
| `ExtraUsbPd` | Conservar trazado; pendiente prueba visual |
| `ExtraAcPlug` | Conservar trazado; pendiente prueba visual |
| `ExtraBatteryLevel` | Conservar trazado; pendiente prueba visual |
| `ExtraClock` | Conservar trazado; pendiente prueba visual |
| `ExtraChevronDown` | Conservar trazado; pendiente prueba visual |
| `ExtraChevronUp` | Conservar trazado; pendiente prueba visual |
| `ExtraClose` | Conservar trazado; pendiente prueba visual |

### Listas (17)

| Identificador | Decisión |
|---|---|
| `Refresh` | Trazado común de actualización |
| `Sun` | Conservar trazado; pendiente prueba visual |
| `Moon` | Conservar trazado; pendiente prueba visual |
| `Close` | Conservar trazado; pendiente prueba visual |
| `FolderMinus` | Conservar trazado; pendiente prueba visual |
| `Drive` | Conservar trazado; pendiente prueba visual |
| `Eye` | Conservar trazado; pendiente prueba visual |
| `EyeOff` | Conservar trazado; pendiente prueba visual |
| `Down` | Conservar trazado; pendiente prueba visual |
| `Up` | Conservar trazado; pendiente prueba visual |
| `Check` | Conservar trazado; pendiente prueba visual |
| `Square` | Conservar trazado; pendiente prueba visual |
| `Circle` | Conservar trazado; pendiente prueba visual |
| `CircleCheck` | Conservar trazado; pendiente prueba visual |
| `Partial` | Conservar trazado; pendiente prueba visual |
| `Stop` | Conservar trazado; pendiente prueba visual |
| `Info` | Trazado común de información |

### Acciones semánticas (12)

| Identificador | Decisión |
|---|---|
| `Accept` | Conservar trazado; pendiente prueba visual |
| `Cancel` | Conservar trazado; pendiente prueba visual |
| `Yes` | Conservar trazado; pendiente prueba visual |
| `No` | Conservar trazado; pendiente prueba visual |
| `Apply` | Conservar trazado; pendiente prueba visual |
| `Close` | Conservar trazado; pendiente prueba visual |
| `Save` | Trazado común de guardado |
| `Restore` | Flecha de restauración corregida |
| `Refresh` | Flecha de actualización corregida |
| `Import` | Conservar trazado; pendiente prueba visual |
| `Export` | Conservar trazado; pendiente prueba visual |
| `Delete` | Papelera común |
