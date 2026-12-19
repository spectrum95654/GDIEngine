# Asistencia visual C++ en GDIStudio

El código fuente sigue siendo la fuente de verdad. Abrir un único CPP, HPP, H o CXX de hasta 2 MiB; no se resuelven includes ni se ejecuta el archivo. No se escribe ningún proyecto ni documento .gdid. Los componentes de muestra utilizan el mismo motor gráfico y datos simulados.

## Patrones editables

```cpp
HWND b = create_action_button(parent, 101, L"Guardar");
place(b, scale(12,dpi), scale(20,dpi), scale(120,dpi), scale(32,dpi));
auto s = gdi_engine::create_slider(parent, 102, 0, 100, 50);
MoveWindow(s, 12, 60, 220, 32, TRUE);
```

Cada declaración directa y única debe tener una única colocación literal en el mismo bloque de llaves. Se reconoce un subconjunto de las fábricas del catálogo. Las cuatro coordenadas deben ser enteros decimales no negativos o cuatro llamadas `scale(entero,dpiVariable)`. Las posiciones físicas se conservan en px y las lógicas en DIP. También se reconocen pintores con un `RECT` directo de cuatro enteros como segundo argumento:

```cpp
paint_card(dc, RECT{10, 20, 230, 124}, dpi, theme, font, valueFont, data);
```

Mover el rectángulo modifica sus bordes izquierdo/derecho y superior/inferior de manera consistente. Los argumentos de datos y estilo se conservan. `paint_predator_active_card` utiliza el pintor Predator real con datos simulados. Otros pintores se representan con su familia de muestra (por ejemplo, el gráfico científico o de series); no se reproducen los datos, variantes ni estilos de la aplicación.

## Patrones adicionales (v0.9.14)

- Asignaciones a miembros (`s->als`, `s.als`) y colocación explícita con `px(literal)`, para las formas locales reconocidas. La coincidencia de nombres es léxica y se bloquean colocaciones múltiples.
- Auxiliares locales de PredatorNative: `label`, `button`, `progress`, `combo`, `add` y `control`, con las firmas y el reenvío reconocidos. Las coordenadas de `control` son relativas a `top`. Solo se editan literales de la llamada; los parámetros predeterminados no se inventan.
- Layout declarativo `constexpr Box` de cuatro enteros (`x,y,w,h`), con expresiones aritméticas acotadas, constantes anteriores y accesores `right()/bottom()` de rectángulos conocidos en el mismo ámbito. Un campo calculado se muestra, pero no se reemplaza por un literal. Los rectángulos se representan por su geometría, no se infiere su tipo visual. Los valores dependientes se recalculan al reabrir/guardar; comprobar restricciones y `static_assert` al compilar.
- Lambda de distribución `p(id,x,y,w,h=24)` con `GetDlgItem` y reenvío a `place` reconocidos: muestra geometría por ID, sin inferir el tipo de HWND creado en otro archivo.
- Bucle canónico `for(int i=0;i<N;++i)` (hasta 16 muestras) con alias de botón y coordenada `px(base+paso*i)`: vista previa de solo lectura. No se expanden bucles arbitrarios ni se ejecutan condiciones.
- El selector inicial prioriza un grupo con campos editables. Cada elemento muestra línea y estado: `[muestra]` para posición desconocida; `[solo lectura]` para geometría conocida pero no editable. Campos sin rango literal están deshabilitados.

## Operación

- Abrir el archivo y elegir un grupo de componentes por padre/bloque/unidad. Los controles con geometría no resuelta se muestran como ejemplos de solo lectura; las llamadas no reconocidas se contabilizan, no se ejecutan ni se modifican.
- Pulsar un control para seleccionar, Ctrl+clic para alternar varios; arrastrar, ajustar por la esquina inferior derecha o usar flechas de 1 px/DIP. El inspector X/Y/ancho/alto permite introducir valores exactos; la cuadrícula visible tiene marcas mayores, y la guía aparece cuando coinciden bordes.
- Alinear izquierda, arriba, derecha o abajo; deshacer/rehacer guarda cambios de selección múltiple como una operación. Las métricas notifican superposición y separaciones; la alerta de recorte de texto es heurística.
- Alternar original/edición para comparar geometría con muestras idénticas y tema actual. Desplazar el lienzo con barras; el selector DPI cambia solo la vista previa a 96, 120, 144 o 192 DPI. Las posiciones físicas no se transforman en DIP.
- Modo interactivo permite probar los controles de muestra sin afectar al documento. La paleta busca nombres, categorías, cabeceras, APIs, eventos y propiedades de los 70 tipos. Copiar ejemplo C++ obtiene un fragmento de la exportación existente para adaptar e insertar manualmente. La biblioteca permite abrir las galerías nativas originales de tarjetas, Predator, RGB, gráficos, OSD y acciones/iconos.
- Revisar la comparación de literales y guardar o guardar como. Se preservan bytes ajenos a los rangos editados, incluidos los saltos de línea. Si el original fue modificado externamente, no se sobrescribe. Los cambios pendientes requieren confirmación antes de abandonar la página.

## Límites del análisis estático

No es un compilador C++. Los bloques bajo directivas condicionales (también guardas `#ifndef`) quedan sin edición; se recomienda `#pragma once` para cabeceras compatibles. No resuelve macros, condiciones, layouts dependientes de variables arbitrarias, bucles generales, alias complejos de handles, referencias indirectas ni archivos externos. Solo reconoce los patrones acotados anteriores. Los grupos representan ámbitos de código, no necesariamente ventanas completas. Los `RECT` calculados y las fábricas no identificadas no se editan. La detección de llamadas es léxica y no garantiza equivalencia semántica; verificar el diff y compilar el consumidor. El reconocimiento de una llamada no significa que se pueda modificar automáticamente cualquier propiedad. En esta versión solo se guarda geometría; los colores, fuentes, iconos, textos, valores y callbacks permanecen intactos. La paleta no inserta automáticamente código ni lo elimina.
