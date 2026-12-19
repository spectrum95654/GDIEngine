# GDIEngine 0.9.21

Corrige C2607 en examples/catalogs/icon_catalog_names.hpp al añadir los dos nombres faltantes en el orden de Glyph: NightLight (Luz nocturna), Leaf (Hoja). Se conserva static_assert, el grosor de los iconos y su geometría. No requiere cambios en PredatorNative.

Validación MSVC pendiente; las advertencias C4456 de Studio no son el motivo del fallo.
