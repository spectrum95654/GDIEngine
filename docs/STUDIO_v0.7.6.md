> Documento histórico: identificadores actualizados a la nomenclatura v0.8.0; los resultados y fechas corresponden a su versión original.

# LedoGDIStudio v0.7.6

Herramienta de desarrollo unificada (Windows x64, MSVC). Autor: Abel Elias Ledo Amachi.

## Compilar y usar

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DLEDO_GDI_TESTS=ON -DLEDO_GDI_BUILD_STUDIO=ON
cmake --build build --config Release --target LedoGDIStudio
.\build\Release\LedoGDIStudio.exe
```

Para ejecutar todas las pruebas automáticas, compilar todos los targets (`cmake --build build --config Release`) y ejecutar `ctest --test-dir build -C Release --output-on-failure`. El target interactivo es único; las pruebas unitarias y de aislamiento siguen siendo ejecutables independientes. No se añaden módulos de producción ni se modifican las API de la biblioteca.

## Secciones

| Sección | Cobertura de la demostración |
|---|---|
| Controles | Entrada decimal, flechas, radios, toggle, slider, combo, menús en cascada, pestañas, tabla, selección múltiple, panel expandible, barras y anillos de progreso |
| Tarjetas y extras | Slider doble, segmentado, validación, botón dividido, toolbar, avisos, capacidad, gráficos de barras, sparkline, tarjeta activa, registro virtualizado y búsqueda |
| Curvas y matrices | Editor CPU/GPU con datos ficticios, pestañas con iconos, matriz editable con grupos CA/batería, árbol, propiedades, captura de atajos, panel expandible, tarjetas seleccionables, splitter, panel técnico, RGB de teclado, diálogo, OSD y prueba de ventana/encabezado |
| Gráficos | Histórico térmico sintético, intervalo, controles básicos |
| Iconos | Catálogo de 122 entradas por categorías, color de icono, casilla |
| Scrollbars | Desplazamiento horizontal y vertical propios |
| Rendimiento | Memoria privada, working set, GDI/USER, benchmark bajo demanda |

Cambiar de sección destruye la página anterior y crea la nueva. Los ajustes de demostración de esa página se reinician; el tema se conserva en la ventana raíz. El contenedor utiliza barras propias para acceder a páginas de mayor tamaño. La prueba de marco, el selector de color, los menús, los diálogos y el OSD pueden abrir sus ventanas auxiliares dentro del mismo proceso. No se consulta hardware, no se registran hotkeys globales, no se crean servicios ni se inicia monitorización continua. El benchmark bloquea la interfaz mientras se ejecuta por solicitud del usuario; el informe CSV puede verse en la página.

## Benchmark sin interfaz

```powershell
$p = Start-Process -FilePath .\build\Release\LedoGDIStudio.exe -ArgumentList @('--benchmark','benchmark.csv') -Wait -PassThru
$p.ExitCode
```

Para ejecutar un ciclo básico de creación/destrucción de páginas sin interacción manual: `LedoGDIStudio.exe --smoke`. CTest ejecuta este modo (`ledo_gdi_studio_smoke`) en Windows. No equivale a una prueba visual completa. GitHub Actions publica LedoGDIStudio.exe y los informes CSV, en vez de los siete antiguos ejecutables de demostración/benchmark.

## Validación y límites

- GCC Linux Release: 21/21 pruebas portables superadas.
- GCC Linux Debug + UBSan: 21/21 pruebas portables superadas.
- MSVC x64 y smoke Win32: pendientes (SDK y entorno Windows no disponibles en la sesión).
- Los siete apartados agrupan las demostraciones existentes y nuevas; no hay una prueba interactiva exhaustiva de cada variante de cada módulo (por ejemplo, bandeja, cada variante OSD, cada combinación de estados y DPI/contraste). La comprobación visual manual y las mediciones reales permanecen pendientes.
- La memoria del catálogo completo no representa la de un consumidor mínimo enlazado selectivamente.
- En la versión histórica 0.7.6 se usaban las denominaciones anteriores; desde v0.8.0 se usan los nombres de este documento.

No se eliminó ningún archivo de la versión anterior. Los seis CPP de demostraciones y el CPP del benchmark se reutilizan como unidades del nuevo target en lugar de compilar ejecutables independientes. Usar un directorio de build limpio para no conservar binarios antiguos.
