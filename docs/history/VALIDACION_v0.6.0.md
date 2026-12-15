> Documento histórico: identificadores actualizados a la nomenclatura v0.8.0; los resultados y fechas corresponden a su versión original.

# LedoGDIEngine v0.6.0 — candidata de integración
By Abel Elias Ledo Amachi · Base v0.5.8 · 15/12/2026

No es una versión estable certificada. Se desarrolló y verificó la parte portable en Linux. Las unidades Win32 nuevas y modificadas aún no han pasado por MSVC ni por un escritorio Windows en esta sesión. No se modificaron los consumidores. No se cambia la licencia ni la autoría.

## Resultado local
- Base v0.5.8: 13/13 pruebas portables Release.
- Candidata: 15/15 pruebas portables Release, 15/15 Debug con GCC UBSan (`-fsanitize=undefined -fno-sanitize-recover=undefined`). Son ejecuciones de modelos, aritmética, selección de catálogos y grafo de dependencias, no pruebas de GUI Win32. Los avisos de estilo preexistentes de GCC no equivalen a errores de compilación.
- No se relaja el test de prohibición de clases ComboBox, ListBox y ScrollBar clásicos explícitos. La tabla opcional y las pestañas usan controles comunes Windows, con aspecto del sistema; la tabla puede tener barras internas nativas. Esta decisión debe validarse visualmente antes de sustituir los listados personalizados de WUHideNative. Las flechas numéricas, radio y progreso se pintan con GDI, pero preservan su control Win32 subyacente.
- 22 módulos opcionales; `widgets` es independiente de los demás. No se introduce ningún renderer, servicio, proceso residente ni temporizador propio permanente. Los controles estándar pueden gestionar sus propios mensajes y temporizadores transitorios.

## 46 puntos: estado real
I = código implementado o ampliado, falta prueba Win32 cuando corresponda. P = avance parcial, no cerrado. V = verificación real pendiente. D = diferido; se conserva lo previo. No debe confundirse I con validación de Windows.

| N.º | Punto | Estado | Evidencia / trabajo pendiente |
|---:|---|:---:|---|
|1|Flechas numéricas|P|Pintor GDI propio; mantiene UpDown nativo para entrada, repetición y accesibilidad. Reemplazo total no realizado.|
|2|Tooltips|I|Encabezado usa la misma asociación que otros controles, con tema explícito; texto copiado según longitud.|
|3|Decimales|I|Punto fijo 0–6 decimales, signo, coma/punto, saturación y tests.|
|4|Iconos de entrada|I|Pintor prestado en área no cliente, conserva EDIT.|
|5|Progreso|I|Factoría HWND; reutiliza DrawContext::progress, estado PBM nativo.|
|6|Radio|I|BS_AUTORADIOBUTTON con pintura GDI, grupo y foco Win32.|
|7|Pestañas|P|Factoría TabControl nativa; pintura común y páginas completas siguen pendientes.|
|8|Expandibles|P|Botón nativo con estado, muestra/oculta panel y devuelve foco; layout a cargo del host.|
|9|Tablas|P|ListView con columnas redimensionables, indicador de orden y comparación del host; apariencia y scroll propios pendientes.|
|10|Menú contextual|I|Mismo popup en coordenadas de pantalla.|
|11|Cascadas laterales|D|Se conservan subniveles en el mismo panel. No se añade otro sistema de ventanas.|
|12|Selección múltiple|P|ListView de una columna, selección nativa; no es dropdown múltiple dibujado.|
|13|Asignaciones|P|Tooltips de tamaño variable y revisión de cambios; falta auditoría exhaustiva y medición.|
|14|Fugas GDI/USER|P|Nuevos tests de repetición de pintura; requieren Windows.|
|15|Repintados|P|place evita movimientos idénticos; menús ya invalidaban filas; auditoría completa pendiente.|
|16|Fuentes/pinceles/lápices|P|Pincel de EDIT sólo cambia con color; flecha popup usa DC_PEN stock; resto pendiente de perfilado.|
|17|Caché iconos|P|Conserva caché acotada de 8 máscaras y corrige color de fallback; no añade cachés sin medición.|
|18|Geometrías|P|Progreso y menú contextual reutilizados; no se ha eliminado toda duplicidad histórica.|
|19|Enlace selectivo|P|Grafo transitivo probado, opciones REF/ICF/LTCG conservadas; verificación PE pendiente.|
|20|RAM y CPU|V|CSV y medición de reposo del arnés; requiere Windows, comparar proceso real.|
|21|Coste por módulo|P|CI registra tamaño de binarios smoke de interacción; no es coste aislado del módulo.|
|22|Tamaño ejecutables|V|CI ya compara consumidor mínimo; resultados PE aún no disponibles.|
|23|Teclado|P|Nuevos controles usan Win32; probar traversal global.|
|24|Foco|P|Expandible devuelve foco; sin gestor global nuevo.|
|25|DPI multimonitor|V|Catálogo PMv2, reescala geometría y fuentes; requiere monitores reales.|
|26|Windows 10/11|V|No se ejecutaron los sistemas.|
|27|Cambio de tema|P|Herencia y nuevos pintores, tooltips unificados; controles nativos opcionales no tienen tema oscuro propio.|
|28|Contraste alto|P|effective_window_theme usa colores del sistema en nuevos pintores; no abarca toda la biblioteca.|
|29|Accesibilidad|V|Conserva controles semánticos nativos; UIA/Narrador personalizados sin certificación.|
|30|Varias ventanas|V|Herencia previa por árbol; pruebas reales pendientes.|
|31|Textos largos|P|Elipsis de DrawContext y tooltip hasta 511 caracteres; revisar otros pintores.|
|32|Dependencias|I|Grafo explícito, cierre transitivo y test para 22 módulos.|
|33|Adaptadores Predator|P|Ya existen módulos opcionales; no se reescriben adaptadores existentes sin consumidores.|
|34|API pública|P|Nuevas APIs documentadas; no se rompe intencionalmente la interfaz fuente; recompilar por cambio de layout de WindowHeader.|
|35|Documentación|P|Guía de integración y matriz; no referencia exhaustiva de todas las APIs históricas.|
|36|Catálogo|P|Segundo ejecutable interactivo junto al catálogo de iconos; no incluye cada variante histórica.|
|37|Regresión visual|P|Tests de píxeles progreso y recursos; falta cobertura de todos los controles.|
|38|MSVC x64|V|CI configura builds aislados; no ejecutado en esta sesión.|
|39|Comparación rendimiento|I|Script PowerShell compara CSV por escenario y DPI; no hay resultados Windows todavía.|
|40|PredatorNative|D|No se suministró su fuente actual en esta conversación.|
|41|WUHideNative|D|Igual.|
|42|NativeNV|D|Igual.|
|43|IGLNative|D|Igual.|
|44|AJ159APEXControl|D|Igual.|
|45|EliteHotkeys|D|Igual.|
|46|GitHub Manager|D|Igual.|

## Validación Windows obligatoria
1. En el repo, ejecutar GitHub Actions o compilar localmente:
   ```powershell
   cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DLEDO_GDI_TESTS=ON
   cmake --build build --config Release
   ctest --test-dir build -C Release --output-on-failure
   ```
2. Abrir `ledo_gdi_control_catalog.exe`, `ledo_gdi_catalog.exe`, `ledo_gdi_window_demo.exe` y `ledo_gdi_scrollbar_demo.exe`. Probar teclado (Tab, Shift+Tab, flechas, Enter, Escape), mantener pulsadas flechas, escribir/pegar números inválidos, cerrar ventanas con popup abierto, ocultar panel con foco interior, ordenar tabla, múltiples selecciones, tooltips y cambios de tema repetidos. Confirmar que no hay ventanas huérfanas.
3. En Windows 10/11, probar a 100/125/150/200%, mover entre monitores, aumentar tamaño de texto, activar contraste alto y Narrador. Verificar geometría, recortes y foco. Los controles nativos pueden verse diferentes.
4. Comparar `ledo_gdi_benchmark.exe` de v0.5.8 y v0.6.0 en el mismo hardware y configuración de energía, con varias ejecuciones. `idle_harness` mide sólo reposo del arnés, no de la aplicación consumidora. Usar WorkingSet, PrivateUsage, CPU y GDI/USER, no sólo working set. Ejemplo:
   ```powershell
   & .\build\Release\ledo_gdi_benchmark.exe | Set-Content candidate.csv
   .\tools\compare-benchmark.ps1 -Baseline baseline.csv -Candidate candidate.csv
   ```
5. Compilar consumidores uno por uno con módulos mínimos. Conservar la base v0.5.8 para revertir. No migrar a tablas/pestañas del módulo widgets sin aceptar su estilo y comprobar RAM/CPU. No trasladar lógica HID/WMI/Windows Update al motor. Verificar funciones de cada aplicación, no sólo apariencia.
