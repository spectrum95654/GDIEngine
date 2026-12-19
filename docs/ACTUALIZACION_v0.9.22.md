# GDIEngine 0.9.22

El registro de GitHub Actions de 0.9.21 muestra 13/14 pruebas nativas aprobadas; `gdi_engine_window` falla en `GetUpdateRect` al recrear el encabezado. El host de la prueba estaba oculto. Se muestra sin activarlo, se verifica visibilidad y se limpia la región antes de comprobar invalidaciones. Se conserva la prueba de reutilización del mismo objeto C++, y se añade comprobación de texto idéntico, región fija del reloj y retirada del texto.

No se modifica el código de producción de dibujo, iconos o geometría. No se requiere cambiar PredatorNative. La corrección debe confirmarse ejecutando CTest bajo MSVC/Windows; las pruebas portables no ejecutan esta prueba Win32.
