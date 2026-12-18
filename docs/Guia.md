# Guía de not_android_menu

## Instalación

Copia `not_android_menu.inc` en la ruta de includes del compilador.

```pawn
#include <a_samp>

#define COLOR_SELECT_TD 0xB878D8FF // Color opcional del cursor
#include <not_android_menu>
```

## Selección y edición

Para recorrer opciones usa `ShowSelectMenu` y procesa `OnSelectMenuClick(playerid, buttonid, bool:cancelled)`. Para ajustar coordenadas usa `ShowEditMenu` y `OnEditMenuClick` con la misma firma. Comprueba la cancelación antes de ejecutar la acción de un botón.

Cada jugador mantiene un panel activo. Actualiza el título y la información después de mostrarlo. Si necesitas recuperar el cursor, vuelve a mostrar el mismo panel. Para terminar utiliza `HideSelectMenu` o `HideEditMenu` según corresponda.

## Integración con YSI

Con la configuración básica, prepara las cadenas con `format` y declara los callbacks públicos en tu script. Para pasar argumentos de formato directamente a los setters, carga `y_va` y define `NAMENU_USE_VA` antes del include. Si utilizas `y_hooks`, activa `NAMENU_HOOK_CALLBACKS` para disponer de callbacks base y evita duplicarlos.

## Recursos

[Ejemplo completo](https://github.com/by-not/not_android_menu/blob/main/test.pwn) · [Referencia y configuración](https://github.com/by-not/not_android_menu/blob/main/README.es.md)
