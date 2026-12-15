# LedoGDIEngine v0.8.0

By Abel Elias Ledo Amachi. Renombrado integral del motor, sin alias de compatibilidad. Namespace `ledo_gdi`; cabeceras `LedoGDI*.hpp`; macros y opciones `LEDO_GDI_*`; target estático `LedoGDIEngine`. El rasterizador se llama `GlyphCanvas` y el contexto de dibujo `DrawContext`.

## Compilación

Motor solamente (por defecto): `cmake -S . -B build -G "Visual Studio 17 2022" -A x64`. Para el catálogo, añadir `-DLEDO_GDI_BUILD_STUDIO=ON` y compilar `--target LedoGDIStudio --config Release`. Las pruebas se habilitan independientemente con `-DLEDO_GDI_TESTS=ON`. Studio y la suite completa requieren los catálogos y módulos completos; las aplicaciones consumidoras pueden seleccionar subconjuntos.

## Identidad visual

El SVG y el ICO multirresolución están en resources. El recurso RC incorpora icono y versión en Studio, que lo carga en su ventana y demostración de encabezado. La generación del recurso se realizó fuera del motor; no añade WIC ni dependencias de codificación de imágenes en ejecución.

## Migración

Utilizar el paquete completo en una carpeta limpia. No combinar archivos de la versión anterior con los nuevos. Los consumidores deben actualizar rutas, targets, namespace, macros y símbolos renombrados, y recompilar. Los documentos históricos conservan su versión de origen pero se han actualizado sus identificadores.

## Validación

GCC Release y Debug con UBSan: 21/21 pruebas portables en cada configuración. Comprobación de inclusiones locales y manifiesto de fuentes. MSVC x64, recurso RC, renderizado, consumo real de recursos e integración de consumidores pendientes de validar en Windows.
