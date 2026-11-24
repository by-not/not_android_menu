/*
	=====================================================
	NOT_ANDROID_MENU.INC - Touch-Friendly Android Menus
	=====================================================
	Author: not
	Version: 1.1
	Date: 2026
	License: MIT

	DESCRIPTION:
	Clickable PlayerTextDraw menu library designed primarily for SA-MP
	Android / mobile players (works on PC too). Provides two ready-to-use
	interactive menus:
	1. SelectMenu: title, info, <<< / >>> arrows, and 2 action buttons
	2. EditMenu: title, info, X/Y/Z coordinate readout, X/Y/Z axis toggles,
	   +/- controls, and 4 action buttons

	MAIN FEATURES:
	- Lazy PlayerTextDraw creation (zero TD slots used when menu is closed)
	- Automatic cleanup when switching menus or on OnPlayerDisconnect
	- Zero external dependencies (requires only <a_samp>, no YSI required)
	- Standard ALS hooks compatible with YSI (y_hooks) and other includes
	- Built-in Latin character conversion for SA-MP TextDraws (pure ASCII source)

	BASIC CONFIGURATION:
	```pawn
	#define COLOR_SELECT_TD 0xB878D8FF // Cursor hover highlight color
	#include <not_android_menu>
	```

	USAGE EXAMPLE:
	```pawn
	ShowSelectMenu(playerid, "Vehicle Shop", "Infernus - $250,000");
	SetSelectMenuButton1(playerid, "~g~~h~Buy");
	SetSelectMenuButton2(playerid, "~r~~h~Exit");

	public OnSelectMenuClick(playerid, buttonid, bool:cancelled)
	{
	    if(cancelled) { HideSelectMenu(playerid); return 1; }
	    if(buttonid == BTN_SELECT_2) HideSelectMenu(playerid);
	    return 1;
	}
	```

	PUBLIC API:
	- SelectMenu: ShowSelectMenu, HideSelectMenu, MouseSelectMenu,
	              SetSelectMenuTitle, SetSelectMenuInfo,
	              SetSelectMenuButton1, SetSelectMenuButton2
	- EditMenu:   ShowEditMenu, HideEditMenu, MouseEditMenu,
	              SetSelectEditTitle, SetSelectEditInfo, SetSelectEditCoord,
	              SetSelectEditButton1..4, GetSelectEditAxis (alias GetSelectEditEje)
	- State:      GetPlayerAndroidMenu(playerid) / AndroidMenuActive[playerid]

	CALLBACKS:
	- OnSelectMenuClick(playerid, buttonid, bool:cancelled)
	- OnEditMenuClick(playerid, buttonid, bool:cancelled)

	COMPATIBILITY:
	- SA-MP 0.3.7 and open.mp
	- Zero external dependencies (requires only <a_samp>)

	=====================================================
*/

#if defined _not_android_menu_included
	#endinput
#endif
#define _not_android_menu_included

#include <a_samp>

//  Configuracion

#if !defined ANDROID_MENU_SELECT_TDCOUNT
	#define ANDROID_MENU_SELECT_TDCOUNT (6)
#endif

#if !defined ANDROID_MENU_EDIT_TDCOUNT
	#define ANDROID_MENU_EDIT_TDCOUNT (12)
#endif

// Color del cursor al activar SelectTextDraw.
// Definir antes del include para sobreescribir.
#if !defined COLOR_SELECT_TD
	#define COLOR_SELECT_TD (0xB878D8FF)
#endif

//  Constantes de botones: SelectMenu

/*
	Indices fijos de los PlayerTextDraws del SelectMenu.
	Se usan como valores en switch(buttonid) en los callbacks.

	[0] Titulo
	[1] Info
	[2] Boton <<< (ATR)
	[3] Boton >>> (SIG)
	[4] Boton 1
	[5] Boton 2
*/
#define BTN_SELECT_TITULO	(0)
#define BTN_SELECT_INFO		(1)
#define BTN_SELECT_ATR		(2)
#define BTN_SELECT_SIG		(3)
#define BTN_SELECT_1		(4)
#define BTN_SELECT_2		(5)

//  Constantes de botones: EditMenu

/*
	Indices fijos de los PlayerTextDraws del EditMenu.
	Se usan como valores en switch(buttonid) en los callbacks.

	[0]  Titulo
	[1]  Info
	[2]  Coordenadas (display, no clickeable)
	[3]  Boton Eje X
	[4]  Boton Eje Y
	[5]  Boton Eje Z
	[6]  Boton + (INC)
	[7]  Boton - (DEC)
	[8]  Boton 1
	[9]  Boton 2
	[10] Boton 3
	[11] Boton 4
*/
#define BTN_EDIT_TITULO		(0)
#define BTN_EDIT_INFO		(1)
#define BTN_EDIT_COORD		(2)
#define BTN_EDIT_X			(3)
#define BTN_EDIT_Y			(4)
#define BTN_EDIT_Z			(5)
#define BTN_EDIT_INC		(6)
#define BTN_EDIT_DEC		(7)
#define BTN_EDIT_1			(8)
#define BTN_EDIT_2			(9)
#define BTN_EDIT_3			(10)
#define BTN_EDIT_4			(11)

//  Identificadores de menu activo ?

#define ANDROID_MENU_NONE		(0)
#define ANDROID_MENU_SELECT		(1)
#define ANDROID_MENU_EDIT		(2)

//  Arrays internos

// TextDraws globales (fondo de cada menu, uno por tipo)
static
	Text:NAMENU_GlobalTD_Select = Text:INVALID_TEXT_DRAW,
	Text:NAMENU_GlobalTD_Edit   = Text:INVALID_TEXT_DRAW;

// TextDraws por jugador
static
	PlayerText:SELECT_MENU_TD[MAX_PLAYERS][ANDROID_MENU_SELECT_TDCOUNT],
	PlayerText:EDIT_MENU_TD[MAX_PLAYERS][ANDROID_MENU_EDIT_TDCOUNT];

// ID del menu activo por jugador (ANDROID_MENU_NONE / SELECT / EDIT)
static NAMENU_ActiveMenu[MAX_PLAYERS];

// Macro de lectura publica del menu activo (solo lectura)
#define AndroidMenuActive[%0]	NAMENU_ActiveMenu[%0]

//  Macros de acceso interno a los TDs ?

#define _SMtd(%0,%1)	SELECT_MENU_TD[%0][%1]
#define _EMtd(%0,%1)	EDIT_MENU_TD[%0][%1]

//  Callbacks publicos (hookear con y_hooks en la gamemode)

/*
	OnSelectMenuClick
	Se dispara cuando el jugador clickea un boton del SelectMenu
	o presiona ESC con el SelectMenu activo.

	Parametros:
		playerid  - ID del jugador
		buttonid  - Constante BTN_SELECT_* del boton presionado (-1 si cancelled)
		cancelled - true si el jugador presiono ESC

	Hookear con y_hooks:
		hook OnSelectMenuClick(playerid, buttonid, bool:cancelled) { ... }
*/
forward OnSelectMenuClick(playerid, buttonid, bool:cancelled);

/*
	OnEditMenuClick
	Se dispara cuando el jugador clickea un boton del EditMenu
	o presiona ESC con el EditMenu activo.

	Parametros:
		playerid  - ID del jugador
		buttonid  - Constante BTN_EDIT_* del boton presionado (-1 si cancelled)
		cancelled - true si el jugador presiono ESC

	Hookear con y_hooks:
		hook OnEditMenuClick(playerid, buttonid, bool:cancelled) { ... }
*/
forward OnEditMenuClick(playerid, buttonid, bool:cancelled);

//      _    _  ____   ____  _  __ _____
//     | |  | |/ __ \ / __ \| |/ // ____|
//     | |__| | |  | | |  | | ' /| (___
//     |  __  | |  | | |  | |  <  \___ \
//     | |  | | |__| | |__| | . \ ____) |
//     |_|  |_|\____/ \____/|_|\_\_____/
//
//

//  Funciones internas de creacion/destruccion ?

// Crea los dos TextDraws globales que sirven de fondo para cada menu.
// Llamado automaticamente desde OnGameModeInit.
// No recibe parametros ni retorna valor util.
static stock _NAMENU_CreateGlobalTDs()
{
	// Fondo SelectMenu
	NAMENU_GlobalTD_Select = TextDrawCreate(320.000, 300.000, "_");
	TextDrawLetterSize(NAMENU_GlobalTD_Select, 0.000, 10.000);
	TextDrawTextSize(NAMENU_GlobalTD_Select, 0.000, 175.000);
	TextDrawAlignment(NAMENU_GlobalTD_Select, 2);
	TextDrawColor(NAMENU_GlobalTD_Select, -1);
	TextDrawUseBox(NAMENU_GlobalTD_Select, 1);
	TextDrawBoxColor(NAMENU_GlobalTD_Select, 150);
	TextDrawSetShadow(NAMENU_GlobalTD_Select, 0);
	TextDrawSetOutline(NAMENU_GlobalTD_Select, 0);
	TextDrawBackgroundColor(NAMENU_GlobalTD_Select, 150);
	TextDrawFont(NAMENU_GlobalTD_Select, 1);
	TextDrawSetProportional(NAMENU_GlobalTD_Select, 1);

	// Fondo EditMenu
	NAMENU_GlobalTD_Edit = TextDrawCreate(550.000, 220.000, "_");
	TextDrawLetterSize(NAMENU_GlobalTD_Edit, 0.000, 13.000);
	TextDrawTextSize(NAMENU_GlobalTD_Edit, 0.000, 150.000);
	TextDrawAlignment(NAMENU_GlobalTD_Edit, 2);
	TextDrawColor(NAMENU_GlobalTD_Edit, -1);
	TextDrawUseBox(NAMENU_GlobalTD_Edit, 1);
	TextDrawBoxColor(NAMENU_GlobalTD_Edit, 150);
	TextDrawSetShadow(NAMENU_GlobalTD_Edit, 1);
	TextDrawSetOutline(NAMENU_GlobalTD_Edit, 1);
	TextDrawBackgroundColor(NAMENU_GlobalTD_Edit, 150);
	TextDrawFont(NAMENU_GlobalTD_Edit, 1);
	TextDrawSetProportional(NAMENU_GlobalTD_Edit, 1);
}

// Destruye los dos TextDraws globales y los marca como INVALID_TEXT_DRAW.
// Llamado automaticamente desde OnGameModeExit.
// No recibe parametros ni retorna valor util.
static stock _NAMENU_DestroyGlobalTDs()
{
	if(NAMENU_GlobalTD_Select != Text:INVALID_TEXT_DRAW)
	{
		TextDrawDestroy(NAMENU_GlobalTD_Select);
		NAMENU_GlobalTD_Select = Text:INVALID_TEXT_DRAW;
	}
	if(NAMENU_GlobalTD_Edit != Text:INVALID_TEXT_DRAW)
	{
		TextDrawDestroy(NAMENU_GlobalTD_Edit);
		NAMENU_GlobalTD_Edit = Text:INVALID_TEXT_DRAW;
	}
}

// Crea todos los PlayerTextDraws del jugador para ambos menus (6 + 12 = 18 TDs).
// Los TDs quedan ocultos hasta que se llame ShowSelectMenu / ShowEditMenu.
// Llamado automaticamente desde OnPlayerConnect.
// Parametros:
//   playerid - ID del jugador
static stock _SM_GetButtonIndex(playerid, PlayerText:clickedid)
{
	for(new i = 0; i < ANDROID_MENU_SELECT_TDCOUNT; i++)
	{
		if(clickedid == _SMtd(playerid, i)) return i;
	}
	return -1;
}

// Traduce un PlayerText:clickedid al indice BTN_EDIT_* correspondiente.
// Itera los TDs del EditMenu del jugador buscando coincidencia.
// Parametros:
//   playerid  - ID del jugador
//   clickedid - PlayerText clickeado por el jugador
// Retorna: indice BTN_EDIT_* (0 a ANDROID_MENU_EDIT_TDCOUNT-1), o -1 si no pertenece al EditMenu
static stock _EM_GetButtonIndex(playerid, PlayerText:clickedid)
{
	for(new i = 0; i < ANDROID_MENU_EDIT_TDCOUNT; i++)
	{
		if(clickedid == _EMtd(playerid, i)) return i;
	}
	return -1;
}

//  Hooks ALS

public OnGameModeInit()
{
	_NAMENU_CreateGlobalTDs();

	#if defined NAMENU_OnGameModeInit
		return NAMENU_OnGameModeInit();
	#else
		return 1;
	#endif
}
#if defined _ALS_OnGameModeInit
	#undef OnGameModeInit
#else
	#define _ALS_OnGameModeInit
#endif
#define OnGameModeInit NAMENU_OnGameModeInit
#if defined NAMENU_OnGameModeInit
	forward NAMENU_OnGameModeInit();
#endif

public OnGameModeExit()
{
	_NAMENU_DestroyGlobalTDs();

	#if defined NAMENU_OnGameModeExit
		return NAMENU_OnGameModeExit();
	#else
		return 1;
	#endif
}
#if defined _ALS_OnGameModeExit
	#undef OnGameModeExit
#else
	#define _ALS_OnGameModeExit
#endif
#define OnGameModeExit NAMENU_OnGameModeExit
#if defined NAMENU_OnGameModeExit
	forward NAMENU_OnGameModeExit();
#endif

public OnPlayerConnect(playerid)
{
	// Inicializar arrays a INVALID. Los TDs se crean al abrir el menu.
	for(new i = 0; i < ANDROID_MENU_SELECT_TDCOUNT; i++)
		SELECT_MENU_TD[playerid][i] = PlayerText:INVALID_TEXT_DRAW;
	for(new i = 0; i < ANDROID_MENU_EDIT_TDCOUNT; i++)
		EDIT_MENU_TD[playerid][i] = PlayerText:INVALID_TEXT_DRAW;
	NAMENU_ActiveMenu[playerid] = ANDROID_MENU_NONE;

	#if defined NAMENU_OnPlayerConnect
		return NAMENU_OnPlayerConnect(playerid);
	#else
		return 1;
	#endif
}
#if defined _ALS_OnPlayerConnect
	#undef OnPlayerConnect
#else
	#define _ALS_OnPlayerConnect
#endif
#define OnPlayerConnect NAMENU_OnPlayerConnect
#if defined NAMENU_OnPlayerConnect
	forward NAMENU_OnPlayerConnect(playerid);
#endif

public OnPlayerDisconnect(playerid, reason)
{
	// Si el jugador se desconecta con un menu abierto, destruir sus TDs
	switch(NAMENU_ActiveMenu[playerid])
	{
		case ANDROID_MENU_SELECT: HideSelectMenu(playerid);
		case ANDROID_MENU_EDIT:   HideEditMenu(playerid);
	}

	#if defined NAMENU_OnPlayerDisconnect
		return NAMENU_OnPlayerDisconnect(playerid, reason);
	#else
		return 1;
	#endif
}
#if defined _ALS_OnPlayerDisconnect
	#undef OnPlayerDisconnect
#else
	#define _ALS_OnPlayerDisconnect
#endif
#define OnPlayerDisconnect NAMENU_OnPlayerDisconnect
#if defined NAMENU_OnPlayerDisconnect
	forward NAMENU_OnPlayerDisconnect(playerid, reason);
#endif

// Captura ESC (INVALID_TEXT_DRAW) y despacha cancelled=true
// al callback del menu activo en ese momento (Select o Edit).
// Si no hay menu activo, pasa el evento al siguiente hook.
public OnPlayerClickTextDraw(playerid, Text:clickedid)
{
	if(clickedid == Text:INVALID_TEXT_DRAW)
	{
		switch(NAMENU_ActiveMenu[playerid])
		{
			case ANDROID_MENU_SELECT:
			{
				CallLocalFunction("OnSelectMenuClick", "iii", playerid, -1, true);
				return 1;
			}
			case ANDROID_MENU_EDIT:
			{
				CallLocalFunction("OnEditMenuClick", "iii", playerid, -1, true);
				return 1;
			}
		}
	}

	#if defined NAMENU_OnPlayerClickTextDraw
		return NAMENU_OnPlayerClickTextDraw(playerid, clickedid);
	#else
		return 1;
	#endif
}
#if defined _ALS_OnPlayerClickTextDraw
	#undef OnPlayerClickTextDraw
#else
	#define _ALS_OnPlayerClickTextDraw
#endif
#define OnPlayerClickTextDraw NAMENU_OnPlayerClickTextDraw
#if defined NAMENU_OnPlayerClickTextDraw
	forward NAMENU_OnPlayerClickTextDraw(playerid, Text:clickedid);
#endif

// Traduce el PlayerText:playertextid a un indice de boton (BTN_SELECT_* o BTN_EDIT_*)
// y despacha cancelled=false al callback del menu activo.
// Si el TD clickeado no pertenece al menu activo, pasa el evento al siguiente hook.
public OnPlayerClickPlayerTextDraw(playerid, PlayerText:playertextid)
{
	switch(NAMENU_ActiveMenu[playerid])
	{
		case ANDROID_MENU_SELECT:
		{
			new btn = _SM_GetButtonIndex(playerid, playertextid);
			if(btn == -1)
			{
				#if defined NAMENU_OnPlayerClickPlayerTD
					return NAMENU_OnPlayerClickPlayerTD(playerid, playertextid);
				#else
					return 1;
				#endif
			}
			CallLocalFunction("OnSelectMenuClick", "iii", playerid, btn, false);
			return 1;
		}
		case ANDROID_MENU_EDIT:
		{
			new btn = _EM_GetButtonIndex(playerid, playertextid);
			if(btn == -1)
			{
				#if defined NAMENU_OnPlayerClickPlayerTD
					return NAMENU_OnPlayerClickPlayerTD(playerid, playertextid);
				#else
					return 1;
				#endif
			}
			CallLocalFunction("OnEditMenuClick", "iii", playerid, btn, false);
			return 1;
		}
	}

	#if defined NAMENU_OnPlayerClickPlayerTD
		return NAMENU_OnPlayerClickPlayerTD(playerid, playertextid);
	#else
		return 1;
	#endif
}
#if defined _ALS_OnPlayerClickPlayerTD
	#undef OnPlayerClickPlayerTextDraw
#else
	#define _ALS_OnPlayerClickPlayerTD
#endif
#define OnPlayerClickPlayerTextDraw NAMENU_OnPlayerClickPlayerTD
#if defined NAMENU_OnPlayerClickPlayerTD
	forward NAMENU_OnPlayerClickPlayerTD(playerid, PlayerText:playertextid);
#endif

//      _____ _   _ _______ ______ _____  ______      _____ ______
//     |_   _| \ | |__   __|  ____|  __ \|  ____/\   / ____|  ____|
//       | | |  \| |  | |  | |__  | |__) | |__ /  \ | |    | |__
//       | | | . ` |  | |  |  __| |  _  /|  __/ /\ \| |    |  __|
//      _| |_| |\  |  | |  | |____| | \ \| | / ____ \ |____| |____
//     |_____|_| \_|  |_|  |______|_|  \_\_|/_/    \_\_____|______|
//
//

//  SELECT MENU: Funciones publicas

/*
	TextDrawFixedLatinoText
	Convierte caracteres latinos (aeioun) a sus equivalentes en Windows-1252
	para evitar problemas de visualizacion en dialogos de SA-MP.

	Parametros:
		text[] - Texto a convertir

	Retorna:
		String con los caracteres convertidos

	Ejemplo:
		new dialogtext[1024];
		format(dialogtext, sizeof(dialogtext), "?Estas seguro de%s esto?", "\u00F3");
		TextDrawFixedLatinoText(dialogtext);
		ShowPlayerDialog(playerid, 0, DIALOG_STYLE_MSGBOX, "Confirmacion", dialogtext, "Si", "No");
*/
static stock TextDrawFixedLatinoText(const text[])
{
	new string[1024];
	new len = strlen(text);
	if(len >= sizeof(string)) len = sizeof(string) - 1;

	for(new i = 0; i < len; i++)
	{
		switch(text[i] & 0xFF)
		{
			case 0xE0: string[i] = 151;
			case 0xE1: string[i] = 152;
			case 0xE2: string[i] = 153;
			case 0xE4: string[i] = 154;
			case 0xC0: string[i] = 128;
			case 0xC1: string[i] = 129;
			case 0xC2: string[i] = 130;
			case 0xC4: string[i] = 131;
			case 0xE8: string[i] = 157;
			case 0xE9: string[i] = 158;
			case 0xEA: string[i] = 159;
			case 0xEB: string[i] = 160;
			case 0xC8: string[i] = 134;
			case 0xC9: string[i] = 135;
			case 0xCA: string[i] = 136;
			case 0xCB: string[i] = 137;
			case 0xEC: string[i] = 161;
			case 0xED: string[i] = 162;
			case 0xEE: string[i] = 163;
			case 0xEF: string[i] = 164;
			case 0xCC: string[i] = 138;
			case 0xCD: string[i] = 139;
			case 0xCE: string[i] = 140;
			case 0xCF: string[i] = 141;
			case 0xF2: string[i] = 165;
			case 0xF3: string[i] = 166;
			case 0xF4: string[i] = 167;
			case 0xF6: string[i] = 168;
			case 0xD2: string[i] = 142;
			case 0xD3: string[i] = 143;
			case 0xD4: string[i] = 144;
			case 0xD6: string[i] = 145;
			case 0xF9: string[i] = 169;
			case 0xFA: string[i] = 170;
			case 0xFB: string[i] = 171;
			case 0xFC: string[i] = 172;
			case 0xD9: string[i] = 146;
			case 0xDA: string[i] = 147;
			case 0xDB: string[i] = 148;
			case 0xDC: string[i] = 149;
			case 0xF1: string[i] = 174;
			case 0xD1: string[i] = 173;
			case 0xBF: string[i] = 175;
			case 0xA1: string[i] = 64;
			default: string[i] = text[i];
		}
	}
	string[len] = EOS;
	return string;
}

/*
	MouseSelectMenu
	Activa el modo clickeable (SelectTextDraw) y marca el SelectMenu como menu activo.
	Util para re-activar el cursor sin volver a mostrar todos los TDs.

	Parametros:
		playerid - ID del jugador

	Retorna:
		true siempre

	Ejemplo:
		MouseSelectMenu(playerid);
*/
stock MouseSelectMenu(playerid)
{
	SelectTextDraw(playerid, COLOR_SELECT_TD);
	NAMENU_ActiveMenu[playerid] = ANDROID_MENU_SELECT;
	return true;
}

/*
	ShowSelectMenu
	Crea los PlayerTextDraws del SelectMenu para este jugador, los muestra
	junto al fondo global y activa el cursor.
	Los TDs se crean aqui para ahorrar IDs cuando el menu no esta activo.

	Parametros:
		playerid - ID del jugador

	Retorna:
		true siempre

	Ejemplo:
		ShowSelectMenu(playerid);
		SetSelectMenuTitle(playerid, "Comprando Auto~n~~y~Sultan");
		SetSelectMenuInfo(playerid, "Precio: $15,000");
*/
stock ShowSelectMenu(playerid)
{
	if(!IsPlayerConnected(playerid)) return false;
	if(NAMENU_ActiveMenu[playerid] == ANDROID_MENU_EDIT) HideEditMenu(playerid);
	// Destruir si por alguna razon ya existian (seguridad)
	for(new i = 0; i < ANDROID_MENU_SELECT_TDCOUNT; i++)
	{
		if(SELECT_MENU_TD[playerid][i] != PlayerText:INVALID_TEXT_DRAW)
		{
			PlayerTextDrawDestroy(playerid, SELECT_MENU_TD[playerid][i]);
			SELECT_MENU_TD[playerid][i] = PlayerText:INVALID_TEXT_DRAW;
		}
	}

	// [0] Titulo
	SELECT_MENU_TD[playerid][0] = CreatePlayerTextDraw(playerid, 320.000, 300.000, "_");
	PlayerTextDrawLetterSize(playerid, SELECT_MENU_TD[playerid][0], 0.250, 1.399);
	PlayerTextDrawTextSize(playerid, SELECT_MENU_TD[playerid][0], 0.000, 175.000);
	PlayerTextDrawAlignment(playerid, SELECT_MENU_TD[playerid][0], 2);
	PlayerTextDrawColor(playerid, SELECT_MENU_TD[playerid][0], -1);
	PlayerTextDrawUseBox(playerid, SELECT_MENU_TD[playerid][0], 1);
	PlayerTextDrawBoxColor(playerid, SELECT_MENU_TD[playerid][0], 150);
	PlayerTextDrawSetShadow(playerid, SELECT_MENU_TD[playerid][0], 0);
	PlayerTextDrawSetOutline(playerid, SELECT_MENU_TD[playerid][0], 0);
	PlayerTextDrawBackgroundColor(playerid, SELECT_MENU_TD[playerid][0], 150);
	PlayerTextDrawFont(playerid, SELECT_MENU_TD[playerid][0], 1);
	PlayerTextDrawSetProportional(playerid, SELECT_MENU_TD[playerid][0], 1);

	// [1] Info
	SELECT_MENU_TD[playerid][1] = CreatePlayerTextDraw(playerid, 235.000, 330.000, "_");
	PlayerTextDrawLetterSize(playerid, SELECT_MENU_TD[playerid][1], 0.300, 1.500);
	PlayerTextDrawTextSize(playerid, SELECT_MENU_TD[playerid][1], 405.000, 0.000);
	PlayerTextDrawAlignment(playerid, SELECT_MENU_TD[playerid][1], 1);
	PlayerTextDrawColor(playerid, SELECT_MENU_TD[playerid][1], -1);
	PlayerTextDrawSetShadow(playerid, SELECT_MENU_TD[playerid][1], 0);
	PlayerTextDrawSetOutline(playerid, SELECT_MENU_TD[playerid][1], 0);
	PlayerTextDrawBackgroundColor(playerid, SELECT_MENU_TD[playerid][1], 150);
	PlayerTextDrawFont(playerid, SELECT_MENU_TD[playerid][1], 1);
	PlayerTextDrawSetProportional(playerid, SELECT_MENU_TD[playerid][1], 1);

	// [2] Boton <<< (ATR)
	SELECT_MENU_TD[playerid][2] = CreatePlayerTextDraw(playerid, 275.000, 350.000, "<<<");
	PlayerTextDrawLetterSize(playerid, SELECT_MENU_TD[playerid][2], 0.300, 1.500);
	PlayerTextDrawTextSize(playerid, SELECT_MENU_TD[playerid][2], 13.000, 70.000);
	PlayerTextDrawAlignment(playerid, SELECT_MENU_TD[playerid][2], 2);
	PlayerTextDrawColor(playerid, SELECT_MENU_TD[playerid][2], -1);
	PlayerTextDrawUseBox(playerid, SELECT_MENU_TD[playerid][2], 1);
	PlayerTextDrawBoxColor(playerid, SELECT_MENU_TD[playerid][2], 150);
	PlayerTextDrawSetShadow(playerid, SELECT_MENU_TD[playerid][2], 1);
	PlayerTextDrawSetOutline(playerid, SELECT_MENU_TD[playerid][2], 0);
	PlayerTextDrawBackgroundColor(playerid, SELECT_MENU_TD[playerid][2], 150);
	PlayerTextDrawFont(playerid, SELECT_MENU_TD[playerid][2], 1);
	PlayerTextDrawSetProportional(playerid, SELECT_MENU_TD[playerid][2], 1);
	PlayerTextDrawSetSelectable(playerid, SELECT_MENU_TD[playerid][2], 1);

	// [3] Boton >>> (SIG)
	SELECT_MENU_TD[playerid][3] = CreatePlayerTextDraw(playerid, 365.000, 350.000, ">>>");
	PlayerTextDrawLetterSize(playerid, SELECT_MENU_TD[playerid][3], 0.300, 1.500);
	PlayerTextDrawTextSize(playerid, SELECT_MENU_TD[playerid][3], 13.000, 70.000);
	PlayerTextDrawAlignment(playerid, SELECT_MENU_TD[playerid][3], 2);
	PlayerTextDrawColor(playerid, SELECT_MENU_TD[playerid][3], -1);
	PlayerTextDrawUseBox(playerid, SELECT_MENU_TD[playerid][3], 1);
	PlayerTextDrawBoxColor(playerid, SELECT_MENU_TD[playerid][3], 150);
	PlayerTextDrawSetShadow(playerid, SELECT_MENU_TD[playerid][3], 1);
	PlayerTextDrawSetOutline(playerid, SELECT_MENU_TD[playerid][3], 0);
	PlayerTextDrawBackgroundColor(playerid, SELECT_MENU_TD[playerid][3], 150);
	PlayerTextDrawFont(playerid, SELECT_MENU_TD[playerid][3], 1);
	PlayerTextDrawSetProportional(playerid, SELECT_MENU_TD[playerid][3], 1);
	PlayerTextDrawSetSelectable(playerid, SELECT_MENU_TD[playerid][3], 1);

	// [4] Boton 1
	SELECT_MENU_TD[playerid][4] = CreatePlayerTextDraw(playerid, 275.000, 372.000, "~g~~h~Confirm");
	PlayerTextDrawLetterSize(playerid, SELECT_MENU_TD[playerid][4], 0.300, 1.500);
	PlayerTextDrawTextSize(playerid, SELECT_MENU_TD[playerid][4], 13.000, 70.000);
	PlayerTextDrawAlignment(playerid, SELECT_MENU_TD[playerid][4], 2);
	PlayerTextDrawColor(playerid, SELECT_MENU_TD[playerid][4], -1);
	PlayerTextDrawUseBox(playerid, SELECT_MENU_TD[playerid][4], 1);
	PlayerTextDrawBoxColor(playerid, SELECT_MENU_TD[playerid][4], 150);
	PlayerTextDrawSetShadow(playerid, SELECT_MENU_TD[playerid][4], 1);
	PlayerTextDrawSetOutline(playerid, SELECT_MENU_TD[playerid][4], 0);
	PlayerTextDrawBackgroundColor(playerid, SELECT_MENU_TD[playerid][4], 150);
	PlayerTextDrawFont(playerid, SELECT_MENU_TD[playerid][4], 1);
	PlayerTextDrawSetProportional(playerid, SELECT_MENU_TD[playerid][4], 1);
	PlayerTextDrawSetSelectable(playerid, SELECT_MENU_TD[playerid][4], 1);

	// [5] Boton 2
	SELECT_MENU_TD[playerid][5] = CreatePlayerTextDraw(playerid, 365.000, 372.000, "~r~~h~Exit");
	PlayerTextDrawLetterSize(playerid, SELECT_MENU_TD[playerid][5], 0.300, 1.500);
	PlayerTextDrawTextSize(playerid, SELECT_MENU_TD[playerid][5], 13.000, 70.000);
	PlayerTextDrawAlignment(playerid, SELECT_MENU_TD[playerid][5], 2);
	PlayerTextDrawColor(playerid, SELECT_MENU_TD[playerid][5], -1);
	PlayerTextDrawUseBox(playerid, SELECT_MENU_TD[playerid][5], 1);
	PlayerTextDrawBoxColor(playerid, SELECT_MENU_TD[playerid][5], 150);
	PlayerTextDrawSetShadow(playerid, SELECT_MENU_TD[playerid][5], 1);
	PlayerTextDrawSetOutline(playerid, SELECT_MENU_TD[playerid][5], 0);
	PlayerTextDrawBackgroundColor(playerid, SELECT_MENU_TD[playerid][5], 150);
	PlayerTextDrawFont(playerid, SELECT_MENU_TD[playerid][5], 1);
	PlayerTextDrawSetProportional(playerid, SELECT_MENU_TD[playerid][5], 1);
	PlayerTextDrawSetSelectable(playerid, SELECT_MENU_TD[playerid][5], 1);

	TextDrawShowForPlayer(playerid, NAMENU_GlobalTD_Select);
	for(new i = 0; i < ANDROID_MENU_SELECT_TDCOUNT; i++)
		PlayerTextDrawShow(playerid, _SMtd(playerid, i));
	MouseSelectMenu(playerid);
	return true;
}

/*
	HideSelectMenu
	Oculta el SelectMenu completo, destruye sus PlayerTextDraws
	y cancela el modo clickeable. Los IDs quedan liberados hasta
	la proxima llamada a ShowSelectMenu.

	Parametros:
		playerid - ID del jugador

	Retorna:
		true siempre

	Ejemplo:
		HideSelectMenu(playerid);
*/
stock HideSelectMenu(playerid)
{
	TextDrawHideForPlayer(playerid, NAMENU_GlobalTD_Select);
	for(new i = 0; i < ANDROID_MENU_SELECT_TDCOUNT; i++)
	{
		if(SELECT_MENU_TD[playerid][i] != PlayerText:INVALID_TEXT_DRAW)
		{
			PlayerTextDrawDestroy(playerid, SELECT_MENU_TD[playerid][i]);
			SELECT_MENU_TD[playerid][i] = PlayerText:INVALID_TEXT_DRAW;
		}
	}
	CancelSelectTextDraw(playerid);
	NAMENU_ActiveMenu[playerid] = ANDROID_MENU_NONE;
	return true;
}

/*
	SetSelectMenuTitle
	Cambia el texto del titulo del SelectMenu.
	Soporta formato tipo printf y codigos de color SA-MP.

	Parametros:
		playerid - ID del jugador
		form[]   - Cadena de formato (soporta %d, %s, %f, ~r~, ~y~, ~n~, etc.)
		va_args  - Argumentos variables para el formato

	Retorna:
		true siempre

	Ejemplo:
		SetSelectMenuTitle(playerid, "Comprando Auto~n~~y~%s", nombreAuto);
*/
stock SetSelectMenuTitle(playerid, const text[])
{
	if(!IsPlayerConnected(playerid) || _SMtd(playerid, BTN_SELECT_TITULO) == PlayerText:INVALID_TEXT_DRAW) return false;
	PlayerTextDrawSetString(playerid, _SMtd(playerid, BTN_SELECT_TITULO), TextDrawFixedLatinoText(text));
	return true;
}

/*
	SetSelectMenuInfo
	Cambia el texto de informacion del SelectMenu.
	Soporta formato tipo printf y codigos de color SA-MP.

	Parametros:
		playerid - ID del jugador
		form[]   - Cadena de formato
		va_args  - Argumentos variables para el formato

	Retorna:
		true siempre

	Ejemplo:
		SetSelectMenuInfo(playerid, "Precio: $%d", precio);
*/
stock SetSelectMenuInfo(playerid, const text[])
{
	if(!IsPlayerConnected(playerid) || _SMtd(playerid, BTN_SELECT_INFO) == PlayerText:INVALID_TEXT_DRAW) return false;
	PlayerTextDrawSetString(playerid, _SMtd(playerid, BTN_SELECT_INFO), TextDrawFixedLatinoText(text));
	return true;
}

/*
	SetSelectMenuButton1 / SetSelectMenuButton2
	Cambia el texto de los botones de accion del SelectMenu.
	Soporta formato tipo printf y codigos de color SA-MP.

	Parametros:
		playerid - ID del jugador
		form[]   - Cadena de formato (maximo 16 chars)
		va_args  - Argumentos variables para el formato

	Retorna:
		true siempre

	Ejemplo:
		SetSelectMenuButton1(playerid, "~g~~h~Confirm");
		SetSelectMenuButton2(playerid, "~r~~h~Exit");
*/
stock SetSelectMenuButton1(playerid, const text[])
{
	if(!IsPlayerConnected(playerid) || _SMtd(playerid, BTN_SELECT_1) == PlayerText:INVALID_TEXT_DRAW) return false;
	PlayerTextDrawSetString(playerid, _SMtd(playerid, BTN_SELECT_1), TextDrawFixedLatinoText(text));
	return true;
}

stock SetSelectMenuButton2(playerid, const text[])
{
	if(!IsPlayerConnected(playerid) || _SMtd(playerid, BTN_SELECT_2) == PlayerText:INVALID_TEXT_DRAW) return false;
	PlayerTextDrawSetString(playerid, _SMtd(playerid, BTN_SELECT_2), TextDrawFixedLatinoText(text));
	return true;
}

//  EDIT MENU: Funciones publicas ?

/*
	MouseEditMenu
	Activa el modo clickeable (SelectTextDraw) y marca el EditMenu como menu activo.
	Util para re-activar el cursor sin volver a mostrar todos los TDs.

	Parametros:
		playerid - ID del jugador

	Retorna:
		true siempre

	Ejemplo:
		MouseEditMenu(playerid);
*/
stock MouseEditMenu(playerid)
{
	SelectTextDraw(playerid, COLOR_SELECT_TD);
	NAMENU_ActiveMenu[playerid] = ANDROID_MENU_EDIT;
	return true;
}

/*
	ShowEditMenu
	Crea los PlayerTextDraws del EditMenu para este jugador, los muestra
	junto al fondo global y activa el cursor.
	Los TDs se crean aqui para ahorrar IDs cuando el menu no esta activo.

	Parametros:
		playerid - ID del jugador

	Retorna:
		true siempre

	Ejemplo:
		ShowEditMenu(playerid);
		SetSelectEditTitle(playerid, "Editando Objeto");
		SetSelectEditCoord(playerid, x, y, z);
*/
stock ShowEditMenu(playerid)
{
	if(!IsPlayerConnected(playerid)) return false;
	if(NAMENU_ActiveMenu[playerid] == ANDROID_MENU_SELECT) HideSelectMenu(playerid);
	// Destruir si por alguna razon ya existian (seguridad)
	for(new i = 0; i < ANDROID_MENU_EDIT_TDCOUNT; i++)
	{
		if(EDIT_MENU_TD[playerid][i] != PlayerText:INVALID_TEXT_DRAW)
		{
			PlayerTextDrawDestroy(playerid, EDIT_MENU_TD[playerid][i]);
			EDIT_MENU_TD[playerid][i] = PlayerText:INVALID_TEXT_DRAW;
		}
	}

	// [0] Titulo
	EDIT_MENU_TD[playerid][0] = CreatePlayerTextDraw(playerid, 550.000, 220.000, "Ajustando Objeto~n~~y~---");
	PlayerTextDrawLetterSize(playerid, EDIT_MENU_TD[playerid][0], 0.200, 1.100);
	PlayerTextDrawTextSize(playerid, EDIT_MENU_TD[playerid][0], 0.000, 150.000);
	PlayerTextDrawAlignment(playerid, EDIT_MENU_TD[playerid][0], 2);
	PlayerTextDrawColor(playerid, EDIT_MENU_TD[playerid][0], -1);
	PlayerTextDrawUseBox(playerid, EDIT_MENU_TD[playerid][0], 1);
	PlayerTextDrawBoxColor(playerid, EDIT_MENU_TD[playerid][0], 150);
	PlayerTextDrawSetShadow(playerid, EDIT_MENU_TD[playerid][0], 0);
	PlayerTextDrawSetOutline(playerid, EDIT_MENU_TD[playerid][0], 0);
	PlayerTextDrawBackgroundColor(playerid, EDIT_MENU_TD[playerid][0], 150);
	PlayerTextDrawFont(playerid, EDIT_MENU_TD[playerid][0], 1);
	PlayerTextDrawSetProportional(playerid, EDIT_MENU_TD[playerid][0], 1);

	// [1] Info
	EDIT_MENU_TD[playerid][1] = CreatePlayerTextDraw(playerid, 475.000, 242.000, "Editando: ~g~~h~Posicion ~w~- Eje: ~b~~h~X ~w~- Original: ~y~0.00");
	PlayerTextDrawLetterSize(playerid, EDIT_MENU_TD[playerid][1], 0.200, 1.100);
	PlayerTextDrawTextSize(playerid, EDIT_MENU_TD[playerid][1], 625.000, 80.000);
	PlayerTextDrawAlignment(playerid, EDIT_MENU_TD[playerid][1], 1);
	PlayerTextDrawColor(playerid, EDIT_MENU_TD[playerid][1], -1);
	PlayerTextDrawSetShadow(playerid, EDIT_MENU_TD[playerid][1], 0);
	PlayerTextDrawSetOutline(playerid, EDIT_MENU_TD[playerid][1], 0);
	PlayerTextDrawBackgroundColor(playerid, EDIT_MENU_TD[playerid][1], 150);
	PlayerTextDrawFont(playerid, EDIT_MENU_TD[playerid][1], 1);
	PlayerTextDrawSetProportional(playerid, EDIT_MENU_TD[playerid][1], 1);

	// [2] Coordenadas (display, no clickeable)
	EDIT_MENU_TD[playerid][2] = CreatePlayerTextDraw(playerid, 550.000, 255.000, "~b~~h~X~w~: 0.00 - ~r~~h~Y~w~: 0.00 - ~g~~h~Z~w~: 0.00");
	PlayerTextDrawLetterSize(playerid, EDIT_MENU_TD[playerid][2], 0.200, 1.100);
	PlayerTextDrawTextSize(playerid, EDIT_MENU_TD[playerid][2], 0.000, 150.000);
	PlayerTextDrawAlignment(playerid, EDIT_MENU_TD[playerid][2], 2);
	PlayerTextDrawColor(playerid, EDIT_MENU_TD[playerid][2], -1);
	PlayerTextDrawUseBox(playerid, EDIT_MENU_TD[playerid][2], 1);
	PlayerTextDrawBoxColor(playerid, EDIT_MENU_TD[playerid][2], 150);
	PlayerTextDrawSetShadow(playerid, EDIT_MENU_TD[playerid][2], 1);
	PlayerTextDrawSetOutline(playerid, EDIT_MENU_TD[playerid][2], 1);
	PlayerTextDrawBackgroundColor(playerid, EDIT_MENU_TD[playerid][2], 150);
	PlayerTextDrawFont(playerid, EDIT_MENU_TD[playerid][2], 1);
	PlayerTextDrawSetProportional(playerid, EDIT_MENU_TD[playerid][2], 1);
	PlayerTextDrawSetSelectable(playerid, EDIT_MENU_TD[playerid][2], 0);

	// [3] Eje X
	EDIT_MENU_TD[playerid][3] = CreatePlayerTextDraw(playerid, 490.000, 275.000, "~b~~h~X");
	PlayerTextDrawLetterSize(playerid, EDIT_MENU_TD[playerid][3], 0.349, 1.899);
	PlayerTextDrawTextSize(playerid, EDIT_MENU_TD[playerid][3], 15.500, 17.500);
	PlayerTextDrawAlignment(playerid, EDIT_MENU_TD[playerid][3], 2);
	PlayerTextDrawColor(playerid, EDIT_MENU_TD[playerid][3], -1);
	PlayerTextDrawUseBox(playerid, EDIT_MENU_TD[playerid][3], 1);
	PlayerTextDrawBoxColor(playerid, EDIT_MENU_TD[playerid][3], 150);
	PlayerTextDrawSetShadow(playerid, EDIT_MENU_TD[playerid][3], 0);
	PlayerTextDrawSetOutline(playerid, EDIT_MENU_TD[playerid][3], 0);
	PlayerTextDrawBackgroundColor(playerid, EDIT_MENU_TD[playerid][3], 150);
	PlayerTextDrawFont(playerid, EDIT_MENU_TD[playerid][3], 1);
	PlayerTextDrawSetProportional(playerid, EDIT_MENU_TD[playerid][3], 1);
	PlayerTextDrawSetSelectable(playerid, EDIT_MENU_TD[playerid][3], 1);

	// [4] Eje Y
	EDIT_MENU_TD[playerid][4] = CreatePlayerTextDraw(playerid, 515.000, 275.000, "~r~~h~Y");
	PlayerTextDrawLetterSize(playerid, EDIT_MENU_TD[playerid][4], 0.349, 1.899);
	PlayerTextDrawTextSize(playerid, EDIT_MENU_TD[playerid][4], 15.500, 17.500);
	PlayerTextDrawAlignment(playerid, EDIT_MENU_TD[playerid][4], 2);
	PlayerTextDrawColor(playerid, EDIT_MENU_TD[playerid][4], -1);
	PlayerTextDrawUseBox(playerid, EDIT_MENU_TD[playerid][4], 1);
	PlayerTextDrawBoxColor(playerid, EDIT_MENU_TD[playerid][4], 150);
	PlayerTextDrawSetShadow(playerid, EDIT_MENU_TD[playerid][4], 0);
	PlayerTextDrawSetOutline(playerid, EDIT_MENU_TD[playerid][4], 0);
	PlayerTextDrawBackgroundColor(playerid, EDIT_MENU_TD[playerid][4], 150);
	PlayerTextDrawFont(playerid, EDIT_MENU_TD[playerid][4], 1);
	PlayerTextDrawSetProportional(playerid, EDIT_MENU_TD[playerid][4], 1);
	PlayerTextDrawSetSelectable(playerid, EDIT_MENU_TD[playerid][4], 1);

	// [5] Eje Z
	EDIT_MENU_TD[playerid][5] = CreatePlayerTextDraw(playerid, 540.000, 275.000, "~g~~h~Z");
	PlayerTextDrawLetterSize(playerid, EDIT_MENU_TD[playerid][5], 0.349, 1.899);
	PlayerTextDrawTextSize(playerid, EDIT_MENU_TD[playerid][5], 15.500, 17.500);
	PlayerTextDrawAlignment(playerid, EDIT_MENU_TD[playerid][5], 2);
	PlayerTextDrawColor(playerid, EDIT_MENU_TD[playerid][5], -1);
	PlayerTextDrawUseBox(playerid, EDIT_MENU_TD[playerid][5], 1);
	PlayerTextDrawBoxColor(playerid, EDIT_MENU_TD[playerid][5], 150);
	PlayerTextDrawSetShadow(playerid, EDIT_MENU_TD[playerid][5], 0);
	PlayerTextDrawSetOutline(playerid, EDIT_MENU_TD[playerid][5], 0);
	PlayerTextDrawBackgroundColor(playerid, EDIT_MENU_TD[playerid][5], 150);
	PlayerTextDrawFont(playerid, EDIT_MENU_TD[playerid][5], 1);
	PlayerTextDrawSetProportional(playerid, EDIT_MENU_TD[playerid][5], 1);
	PlayerTextDrawSetSelectable(playerid, EDIT_MENU_TD[playerid][5], 1);

	// [6] Incrementar (+)
	EDIT_MENU_TD[playerid][6] = CreatePlayerTextDraw(playerid, 585.000, 275.000, "+");
	PlayerTextDrawLetterSize(playerid, EDIT_MENU_TD[playerid][6], 0.349, 1.899);
	PlayerTextDrawTextSize(playerid, EDIT_MENU_TD[playerid][6], 15.500, 17.500);
	PlayerTextDrawAlignment(playerid, EDIT_MENU_TD[playerid][6], 2);
	PlayerTextDrawColor(playerid, EDIT_MENU_TD[playerid][6], -1);
	PlayerTextDrawUseBox(playerid, EDIT_MENU_TD[playerid][6], 1);
	PlayerTextDrawBoxColor(playerid, EDIT_MENU_TD[playerid][6], 150);
	PlayerTextDrawSetShadow(playerid, EDIT_MENU_TD[playerid][6], 0);
	PlayerTextDrawSetOutline(playerid, EDIT_MENU_TD[playerid][6], 0);
	PlayerTextDrawBackgroundColor(playerid, EDIT_MENU_TD[playerid][6], 150);
	PlayerTextDrawFont(playerid, EDIT_MENU_TD[playerid][6], 1);
	PlayerTextDrawSetProportional(playerid, EDIT_MENU_TD[playerid][6], 1);
	PlayerTextDrawSetSelectable(playerid, EDIT_MENU_TD[playerid][6], 1);

	// [7] Decrementar (-)
	EDIT_MENU_TD[playerid][7] = CreatePlayerTextDraw(playerid, 610.000, 275.000, "-");
	PlayerTextDrawLetterSize(playerid, EDIT_MENU_TD[playerid][7], 0.349, 1.899);
	PlayerTextDrawTextSize(playerid, EDIT_MENU_TD[playerid][7], 15.500, 17.500);
	PlayerTextDrawAlignment(playerid, EDIT_MENU_TD[playerid][7], 2);
	PlayerTextDrawColor(playerid, EDIT_MENU_TD[playerid][7], -1);
	PlayerTextDrawUseBox(playerid, EDIT_MENU_TD[playerid][7], 1);
	PlayerTextDrawBoxColor(playerid, EDIT_MENU_TD[playerid][7], 150);
	PlayerTextDrawSetShadow(playerid, EDIT_MENU_TD[playerid][7], 0);
	PlayerTextDrawSetOutline(playerid, EDIT_MENU_TD[playerid][7], 0);
	PlayerTextDrawBackgroundColor(playerid, EDIT_MENU_TD[playerid][7], 150);
	PlayerTextDrawFont(playerid, EDIT_MENU_TD[playerid][7], 1);
	PlayerTextDrawSetProportional(playerid, EDIT_MENU_TD[playerid][7], 1);
	PlayerTextDrawSetSelectable(playerid, EDIT_MENU_TD[playerid][7], 1);

	// [8] Boton 1
	EDIT_MENU_TD[playerid][8] = CreatePlayerTextDraw(playerid, 515.000, 320.000, "Edit Rotation");
	PlayerTextDrawLetterSize(playerid, EDIT_MENU_TD[playerid][8], 0.250, 1.299);
	PlayerTextDrawTextSize(playerid, EDIT_MENU_TD[playerid][8], 11.000, 67.500);
	PlayerTextDrawAlignment(playerid, EDIT_MENU_TD[playerid][8], 2);
	PlayerTextDrawColor(playerid, EDIT_MENU_TD[playerid][8], -1);
	PlayerTextDrawUseBox(playerid, EDIT_MENU_TD[playerid][8], 1);
	PlayerTextDrawBoxColor(playerid, EDIT_MENU_TD[playerid][8], 150);
	PlayerTextDrawSetShadow(playerid, EDIT_MENU_TD[playerid][8], 0);
	PlayerTextDrawSetOutline(playerid, EDIT_MENU_TD[playerid][8], 0);
	PlayerTextDrawBackgroundColor(playerid, EDIT_MENU_TD[playerid][8], 150);
	PlayerTextDrawFont(playerid, EDIT_MENU_TD[playerid][8], 1);
	PlayerTextDrawSetProportional(playerid, EDIT_MENU_TD[playerid][8], 1);
	PlayerTextDrawSetSelectable(playerid, EDIT_MENU_TD[playerid][8], 1);

	// [9] Boton 2
	EDIT_MENU_TD[playerid][9] = CreatePlayerTextDraw(playerid, 597.500, 300.000, "Save");
	PlayerTextDrawLetterSize(playerid, EDIT_MENU_TD[playerid][9], 0.250, 1.299);
	PlayerTextDrawTextSize(playerid, EDIT_MENU_TD[playerid][9], 11.000, 42.500);
	PlayerTextDrawAlignment(playerid, EDIT_MENU_TD[playerid][9], 2);
	PlayerTextDrawColor(playerid, EDIT_MENU_TD[playerid][9], -1);
	PlayerTextDrawUseBox(playerid, EDIT_MENU_TD[playerid][9], 1);
	PlayerTextDrawBoxColor(playerid, EDIT_MENU_TD[playerid][9], 150);
	PlayerTextDrawSetShadow(playerid, EDIT_MENU_TD[playerid][9], 0);
	PlayerTextDrawSetOutline(playerid, EDIT_MENU_TD[playerid][9], 0);
	PlayerTextDrawBackgroundColor(playerid, EDIT_MENU_TD[playerid][9], 150);
	PlayerTextDrawFont(playerid, EDIT_MENU_TD[playerid][9], 1);
	PlayerTextDrawSetProportional(playerid, EDIT_MENU_TD[playerid][9], 1);
	PlayerTextDrawSetSelectable(playerid, EDIT_MENU_TD[playerid][9], 1);

	// [10] Boton 3
	EDIT_MENU_TD[playerid][10] = CreatePlayerTextDraw(playerid, 515.000, 300.000, "Camera");
	PlayerTextDrawLetterSize(playerid, EDIT_MENU_TD[playerid][10], 0.250, 1.299);
	PlayerTextDrawTextSize(playerid, EDIT_MENU_TD[playerid][10], 11.000, 67.500);
	PlayerTextDrawAlignment(playerid, EDIT_MENU_TD[playerid][10], 2);
	PlayerTextDrawColor(playerid, EDIT_MENU_TD[playerid][10], -1);
	PlayerTextDrawUseBox(playerid, EDIT_MENU_TD[playerid][10], 1);
	PlayerTextDrawBoxColor(playerid, EDIT_MENU_TD[playerid][10], 150);
	PlayerTextDrawSetShadow(playerid, EDIT_MENU_TD[playerid][10], 0);
	PlayerTextDrawSetOutline(playerid, EDIT_MENU_TD[playerid][10], 0);
	PlayerTextDrawBackgroundColor(playerid, EDIT_MENU_TD[playerid][10], 150);
	PlayerTextDrawFont(playerid, EDIT_MENU_TD[playerid][10], 1);
	PlayerTextDrawSetProportional(playerid, EDIT_MENU_TD[playerid][10], 1);
	PlayerTextDrawSetSelectable(playerid, EDIT_MENU_TD[playerid][10], 1);

	// [11] Boton 4
	EDIT_MENU_TD[playerid][11] = CreatePlayerTextDraw(playerid, 597.500, 320.000, "Salir");
	PlayerTextDrawLetterSize(playerid, EDIT_MENU_TD[playerid][11], 0.250, 1.299);
	PlayerTextDrawTextSize(playerid, EDIT_MENU_TD[playerid][11], 11.000, 42.500);
	PlayerTextDrawAlignment(playerid, EDIT_MENU_TD[playerid][11], 2);
	PlayerTextDrawColor(playerid, EDIT_MENU_TD[playerid][11], -1);
	PlayerTextDrawUseBox(playerid, EDIT_MENU_TD[playerid][11], 1);
	PlayerTextDrawBoxColor(playerid, EDIT_MENU_TD[playerid][11], 150);
	PlayerTextDrawSetShadow(playerid, EDIT_MENU_TD[playerid][11], 0);
	PlayerTextDrawSetOutline(playerid, EDIT_MENU_TD[playerid][11], 0);
	PlayerTextDrawBackgroundColor(playerid, EDIT_MENU_TD[playerid][11], 150);
	PlayerTextDrawFont(playerid, EDIT_MENU_TD[playerid][11], 1);
	PlayerTextDrawSetProportional(playerid, EDIT_MENU_TD[playerid][11], 1);
	PlayerTextDrawSetSelectable(playerid, EDIT_MENU_TD[playerid][11], 1);

	TextDrawShowForPlayer(playerid, NAMENU_GlobalTD_Edit);
	for(new i = 0; i < ANDROID_MENU_EDIT_TDCOUNT; i++)
		PlayerTextDrawShow(playerid, _EMtd(playerid, i));
	MouseEditMenu(playerid);
	return true;
}

/*
	HideEditMenu
	Oculta el EditMenu completo, destruye sus PlayerTextDraws
	y cancela el modo clickeable. Los IDs quedan liberados hasta
	la proxima llamada a ShowEditMenu.

	Parametros:
		playerid - ID del jugador

	Retorna:
		true siempre

	Ejemplo:
		HideEditMenu(playerid);
*/
stock HideEditMenu(playerid)
{
	TextDrawHideForPlayer(playerid, NAMENU_GlobalTD_Edit);
	for(new i = 0; i < ANDROID_MENU_EDIT_TDCOUNT; i++)
	{
		if(EDIT_MENU_TD[playerid][i] != PlayerText:INVALID_TEXT_DRAW)
		{
			PlayerTextDrawDestroy(playerid, EDIT_MENU_TD[playerid][i]);
			EDIT_MENU_TD[playerid][i] = PlayerText:INVALID_TEXT_DRAW;
		}
	}
	CancelSelectTextDraw(playerid);
	NAMENU_ActiveMenu[playerid] = ANDROID_MENU_NONE;
	return true;
}

/*
	SetSelectEditTitle
	Cambia el titulo del EditMenu.
	Soporta formato tipo printf y codigos de color SA-MP.

	Parametros:
		playerid - ID del jugador
		form[]   - Cadena de formato (maximo 64 chars)
		va_args  - Argumentos variables para el formato

	Retorna:
		true siempre

	Ejemplo:
		SetSelectEditTitle(playerid, "Editando: ~y~%s", nombreObjeto);
*/
stock SetSelectEditTitle(playerid, const text[])
{
	if(!IsPlayerConnected(playerid) || _EMtd(playerid, BTN_EDIT_TITULO) == PlayerText:INVALID_TEXT_DRAW) return false;
	PlayerTextDrawSetString(playerid, _EMtd(playerid, BTN_EDIT_TITULO), TextDrawFixedLatinoText(text));
	return true;
}

/*
	SetSelectEditInfo
	Cambia el texto de informacion del EditMenu.
	Soporta formato tipo printf y codigos de color SA-MP.

	Parametros:
		playerid - ID del jugador
		form[]   - Cadena de formato (maximo 128 chars)
		va_args  - Argumentos variables para el formato

	Retorna:
		true siempre

	Ejemplo:
		SetSelectEditInfo(playerid, "Editando: ~g~~h~Posicion ~w~- Eje: ~b~~h~X ~w~- Original: ~y~%.2f", valorOriginal);
*/
stock SetSelectEditInfo(playerid, const text[])
{
	if(!IsPlayerConnected(playerid) || _EMtd(playerid, BTN_EDIT_INFO) == PlayerText:INVALID_TEXT_DRAW) return false;
	PlayerTextDrawSetString(playerid, _EMtd(playerid, BTN_EDIT_INFO), TextDrawFixedLatinoText(text));
	return true;
}

/*
	SetSelectEditCoord
	Actualiza el display de coordenadas X/Y/Z del EditMenu con colores por eje.

	Parametros:
		playerid - ID del jugador
		Float:x  - Coordenada X (mostrada en azul)
		Float:y  - Coordenada Y (mostrada en rojo)
		Float:z  - Coordenada Z (mostrada en verde)

	Retorna:
		true siempre

	Ejemplo:
		SetSelectEditCoord(playerid, posX, posY, posZ);
*/
stock SetSelectEditCoord(playerid, Float:x, Float:y, Float:z)
{
	if(!IsPlayerConnected(playerid) || _EMtd(playerid, BTN_EDIT_COORD) == PlayerText:INVALID_TEXT_DRAW) return false;
	new string[64];
	format(string, sizeof(string), "~b~~h~X~w~: %.2f - ~r~~h~Y~w~: %.2f - ~g~~h~Z~w~: %.2f", x, y, z);
	PlayerTextDrawSetString(playerid, _EMtd(playerid, BTN_EDIT_COORD), string);
	return true;
}

/*
	SetSelectEditButton1 / SetSelectEditButton2 / SetSelectEditButton3 / SetSelectEditButton4
	Cambia el texto de los botones de accion del EditMenu y los muestra.
	Soporta formato tipo printf y codigos de color SA-MP.

	Parametros:
		playerid - ID del jugador
		form[]   - Cadena de formato (maximo 16 chars)
		va_args  - Argumentos variables para el formato

	Retorna:
		true siempre

	Ejemplo:
		SetSelectEditButton1(playerid, "Edit. Rot.");
		SetSelectEditButton2(playerid, "~g~Guardar");
		SetSelectEditButton3(playerid, "Camara");
		SetSelectEditButton4(playerid, "~r~Salir");
*/
stock SetSelectEditButton1(playerid, const text[])
{
	if(!IsPlayerConnected(playerid) || _EMtd(playerid, BTN_EDIT_1) == PlayerText:INVALID_TEXT_DRAW) return false;
	PlayerTextDrawSetString(playerid, _EMtd(playerid, BTN_EDIT_1), TextDrawFixedLatinoText(text));
	PlayerTextDrawShow(playerid, _EMtd(playerid, BTN_EDIT_1));
	return true;
}

stock SetSelectEditButton2(playerid, const text[])
{
	if(!IsPlayerConnected(playerid) || _EMtd(playerid, BTN_EDIT_2) == PlayerText:INVALID_TEXT_DRAW) return false;
	PlayerTextDrawSetString(playerid, _EMtd(playerid, BTN_EDIT_2), TextDrawFixedLatinoText(text));
	PlayerTextDrawShow(playerid, _EMtd(playerid, BTN_EDIT_2));
	return true;
}

stock SetSelectEditButton3(playerid, const text[])
{
	if(!IsPlayerConnected(playerid) || _EMtd(playerid, BTN_EDIT_3) == PlayerText:INVALID_TEXT_DRAW) return false;
	PlayerTextDrawSetString(playerid, _EMtd(playerid, BTN_EDIT_3), TextDrawFixedLatinoText(text));
	PlayerTextDrawShow(playerid, _EMtd(playerid, BTN_EDIT_3));
	return true;
}

stock SetSelectEditButton4(playerid, const text[])
{
	if(!IsPlayerConnected(playerid) || _EMtd(playerid, BTN_EDIT_4) == PlayerText:INVALID_TEXT_DRAW) return false;
	PlayerTextDrawSetString(playerid, _EMtd(playerid, BTN_EDIT_4), TextDrawFixedLatinoText(text));
	PlayerTextDrawShow(playerid, _EMtd(playerid, BTN_EDIT_4));
	return true;
}

/*
	GetSelectEditEje
	Retorna la cadena con el codigo de color SA-MP del eje solicitado.

	Parametros:
		ejeid - Indice del eje: 0 = X (azul), 1 = Y (rojo), 2 = Z (verde)

	Retorna:
		String con el codigo de color y la letra del eje (ej: "~b~~h~X")
		String vacio si ejeid esta fuera de rango

	Ejemplo:
		new eje[8];
		strcpy(eje, GetSelectEditEje(0)); // "~b~~h~X"
		SetSelectEditInfo(playerid, "Editando eje: %s", eje);
*/
stock GetPlayerAndroidMenu(playerid)
{
	if(!(0 <= playerid < MAX_PLAYERS)) return ANDROID_MENU_NONE;
	return NAMENU_ActiveMenu[playerid];
}

stock GetSelectEditAxis(axisid)
{
	new string[12];
	switch(axisid)
	{
		case 0: format(string, sizeof(string), "~b~~h~X");
		case 1: format(string, sizeof(string), "~r~~h~Y");
		case 2: format(string, sizeof(string), "~g~~h~Z");
	}
	return string;
}

stock GetSelectEditEje(ejeid) return GetSelectEditAxis(ejeid);

// # END :D
