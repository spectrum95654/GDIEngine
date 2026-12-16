# v0.8.12 — Inicio del alcance 281–310

Los puntos 281–310 quedan autorizados, sin dar por cerrados los pendientes 1–280.

- 281: ya existen `create_expandable`, `layout_expandable` y `bind_expandable_stack`; se conservan.
- 282: `set_section_expanded` permite estado independiente o acordeón exclusivo; aún no conectado a los HWND.
- 283–298: pendientes de consolidar las API existentes y ampliar prestaciones. No se introducen duplicados.
- 299–300: ya existe `stack_layout` horizontal/vertical; se añade `inset_layout` para márgenes DPI.
- 301: `GridLayout::cell` calcula cuadrículas de pistas iguales, separaciones y spans; no es el DataGrid de datos.
- 302: `anchored_layout` conserva márgenes de bordes anclados, estira o centra según las banderas; coordenadas relativas al padre.
- 303–310: pendientes. No hay diseñador visual ni generación de código añadidos.

Ejemplo (coordenadas físicas, márgenes/gaps lógicos):
```cpp
using namespace ledo_gdi;
GridLayout grid{{0,0,640,400},96,3,2,8,8,{8,8,8,8}};
Box area = grid.cell(0,0,2,1);
Box resized = anchored_layout({10,10,100,30},{0,0,640,400},
                             {0,0,800,500},AnchorLeft|AnchorRight|AnchorTop);
bool sections[]{true,false,false};
set_section_expanded(sections,3,1,true,true);
```
Los modelos son independientes de Win32, no reservan memoria dinámica y no crean temporizadores ni ventanas. El host aplica las coordenadas y el estado. Pruebas portables cubren DPI, espacios insuficientes, spans inválidos y acordeón. La integración visual y validación MSVC siguen pendientes.
