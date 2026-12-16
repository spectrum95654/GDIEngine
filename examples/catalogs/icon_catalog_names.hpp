#pragma once
#include "LedoGDIPredator.hpp"
#include "LedoGDIList.hpp"
#include "LedoGDIAction.hpp"
namespace studio::icon_catalog {
using namespace ledo_gdi;
constexpr const wchar_t* basic_names[]={L"Pantalla",L"Memoria RAM",L"Tarjeta gráfica",L"Informe",L"Actualizar",L"Guardar",L"Buscar",L"Filtrar",L"Copiar",L"Pegar",L"Añadir",L"Quitar",L"Eliminar",L"Editar",L"Carpeta",L"Abrir carpeta",L"Archivo",L"Nuevo archivo",L"Wi-Fi",L"Bluetooth",L"Ethernet",L"USB",L"Unidad",L"Ratón",L"Gráfico de barras",L"Histórico",L"Editor de curvas",L"Actividad",L"Temperatura",L"Advertencia",L"Error",L"Éxito",L"Pausa",L"Bloquear",L"Desbloquear",L"Terminal",L"Árbol"};
constexpr const wchar_t* predator_names[]={L"Iluminación",L"Refrigeración",L"Sistema",L"Perfiles",L"Energía CPU",L"Automático",L"Máximo",L"Personalizado",L"Térmico",L"Teclado RGB",L"Botón de perfiles",L"Logotipo de la tapa",L"Efectos",L"Brillo",L"Velocidad",L"Dirección",L"CPU",L"Turbo CPU",L"GPU",L"Guardar",L"Restaurar",L"Aceptar",L"Batería",L"Detener",L"Cancelar",L"Exportar",L"Importar",L"Repetir",L"Configuración",L"Información",L"Eco",L"Silencioso",L"Equilibrado",L"Rendimiento",L"Turbo",L"OSD Turbo",L"OSD Rendimiento",L"OSD Equilibrado",L"OSD Silencioso",L"OSD Eco",L"Mayúsculas bloqueadas",L"Mayúsculas libres",L"Numérico bloqueado",L"Numérico libre",L"Micrófono silenciado",L"Micrófono activo",L"Panel táctil desactivado",L"Panel táctil activo",L"Emblema",L"USB-C PD",L"Cargador CA",L"Nivel de batería",L"Reloj",L"Expandir",L"Contraer",L"Cerrar"};
constexpr const wchar_t* list_names[]={L"Actualizar",L"Sol",L"Luna",L"Cerrar",L"Limpiar carpeta",L"Unidad",L"Visible",L"Oculto",L"Expandir",L"Contraer",L"Casilla marcada",L"Casilla vacía",L"Círculo vacío",L"Círculo marcado",L"Selección parcial",L"Detener",L"Información"};
static_assert(sizeof(basic_names)/sizeof(*basic_names)==static_cast<unsigned>(Glyph::Count));
static_assert(sizeof(predator_names)/sizeof(*predator_names)==static_cast<unsigned>(PredatorGlyph::Count));
static_assert(sizeof(list_names)/sizeof(*list_names)==static_cast<unsigned>(ListGlyph::Count));
}
