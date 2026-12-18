# not_android_menu

[Guide (ES)](docs/Guia.md) · [Changes (ES)](docs/Cambios.md)

> **Language:** English | [Español](README.es.md)

Touch-friendly clickable **PlayerTextDraw** menus for **SA-MP** and **open.mp**, tailored for Android / mobile clients (and fully usable on PC).

## Included Menus

- **SelectMenu:** Title, info text, `<<<` / `>>>` navigation buttons, and 2 action buttons.
- **EditMenu:** Title, info text, live `X / Y / Z` coordinate display, `X / Y / Z` axis buttons, `+` / `-` buttons, and 4 action buttons.

## Features

- Lazy PlayerTextDraw creation (zero slots used when closed).
- Zero external dependencies (requires only `<a_samp>`).
- Optional callbacks dispatched via `CallLocalFunction` (works with or without YSI `y_hooks`).
- Automatic cleanup on menu switch and `OnPlayerDisconnect`.

## Installation

```pawn
#include <a_samp>

#define COLOR_SELECT_TD 0xB878D8FF // Optional cursor highlight color
#include <not_android_menu>
```

## Quick Start

```pawn
ShowSelectMenu(playerid);
SetSelectMenuTitle(playerid, "Vehicle Shop");
SetSelectMenuInfo(playerid, "Infernus - $250,000");
SetSelectMenuButton1(playerid, "~g~~h~Buy");
SetSelectMenuButton2(playerid, "~r~~h~Exit");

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

## License

Released under the [MIT License](LICENSE).

## Configuration and compatibility

By default setters take text and your script defines the callbacks. Include y_va and define NAMENU_USE_VA for formatting. Define NAMENU_HOOK_CALLBACKS for base y_hooks callbacks. Hiding an inactive panel leaves the cursor alone. Reopening the current panel preserves its contents.
