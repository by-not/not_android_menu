# not_android_menu

[Guía de uso](docs/Guia.md) · [Cambios frente a la versión anterior](docs/Cambios.md)

> **Idioma:** [English](README.md) | Español

Menús clickeables mediante **PlayerTextDraws** pensados para jugadores de **SA-MP Android / móvil** (totalmente funcionales también en PC) para **SA-MP** y **open.mp**.

## Menús incluidos

- **SelectMenu:** Título, información, flechas `<<<` / `>>>` y 2 botones de acción.
- **EditMenu:** Título, información, visor de coordenadas `X / Y / Z`, botones de eje `X / Y / Z`, controles `+` / `-` y 4 botones de acción.

## Características

- Creación *lazy* de PlayerTextDraws (cero slots ocupados cuando el menú está cerrado).
- Sin dependencias externas (solo requiere `<a_samp>`).
- Callbacks despachados con `CallLocalFunction` (funciona con o sin `y_hooks`).
- Limpieza automática al cambiar de menú y en `OnPlayerDisconnect`.

## Instalación

```pawn
#include <a_samp>

#define COLOR_SELECT_TD 0xB878D8FF // Color opcional del cursor
#include <not_android_menu>
```

## Uso rápido

```pawn
ShowSelectMenu(playerid);
SetSelectMenuTitle(playerid, "Concesionario");
SetSelectMenuInfo(playerid, "Infernus - $250,000");
SetSelectMenuButton1(playerid, "~g~~h~Comprar");
SetSelectMenuButton2(playerid, "~r~~h~Salir");

public OnSelectMenuClick(playerid, buttonid, bool:cancelled)
{
    if(cancelled || buttonid == BTN_SELECT_2)
    {
        HideSelectMenu(playerid);
        return 1;
    }
    return 1;
}
```

## Licencia

Distribuido bajo la [Licencia MIT](LICENSE).

## Configuración y compatibilidad

Por defecto los setters aceptan texto y los callbacks se definen en tu script. Para utilizar argumentos de formato, incluye y_va y define NAMENU_USE_VA. Con NAMENU_HOOK_CALLBACKS se añaden implementaciones base para y_hooks. No declares callbacks públicos duplicados en ese modo. Cerrar el panel equivocado devuelve false y conserva el cursor. Volver a mostrar el mismo panel reactiva el cursor y conserva sus valores.
