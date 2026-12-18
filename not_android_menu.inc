/*
	=====================================================
	NOT_ANDROID_MENU.INC - Menús Android via TextDraw
	=====================================================
	Autor: not
	Versión: 2.0
	Fecha: Marzo 2026

	DESCRIPCIÓN:
	Sistema de menús clickeables para jugadores Android en SA-MP.
	Autogestiona la creación y destrucción de todos sus TextDraws
	(globales y por jugador) sin depender de ningún sistema externo.
	Expone dos menús reutilizables (SelectMenu y EditMenu) con sus
	propios callbacks, permitiendo usar constantes de botón en switch
	en lugar de comparar IDs de textdraw directamente.

	MENÚS DISPONIBLES:

	1. SELECT MENU
	   - Fondo global + 6 PlayerTextDraws por jugador
	   - Navegación: BTN_SELECT_ATR (<<<) / BTN_SELECT_SIG (>>>)
	   - Acciones:   BTN_SELECT_1 / BTN_SELECT_2
	   - Texto:      Título + Info
	   - Hook:       hook OnSelectMenuClick(playerid, buttonid, bool:cancelled) {}

	2. EDIT MENU
	   - Fondo global + 12 PlayerTextDraws por jugador
	   - Ejes:       BTN_EDIT_X / BTN_EDIT_Y / BTN_EDIT_Z
	   - Control:    BTN_EDIT_INC (+) / BTN_EDIT_DEC (-)
	   - Acciones:   BTN_EDIT_1 / BTN_EDIT_2 / BTN_EDIT_3 / BTN_EDIT_4
	   - Texto:      Título + Info + Coordenadas
	   - Hook:       hook OnEditMenuClick(playerid, buttonid, bool:cancelled) {}

	CICLO DE VIDA DE TEXTDRAWS:
	- Globales:    creados en OnGameModeInit, destruidos en OnGameModeExit.
	- Por jugador: creados en ShowSelectMenu / ShowEditMenu al abrir el menú,
	  destruidos en HideSelectMenu / HideEditMenu al cerrarlo (o en OnPlayerDisconnect
	  si el jugador se desconecta con el menú abierto). Los IDs solo se consumen
	  mientras el menú está visible, liberándolos cuando no se usan.

	EJEMPLO DE USO (SelectMenu):
	```pawn
	// Abrir menú
	ShowSelectMenu(playerid);
	SetSelectMenuTitle(playerid, "Comprando Auto~n~~y~Sultan");
	SetSelectMenuInfo(playerid, "Precio: $15,000");
	SetSelectMenuButton1(playerid, "~g~~h~Comprar");
	SetSelectMenuButton2(playerid, "~r~~h~Salir");

	// Hookear el callback con y_hooks (en cualquier .pwn del gamemode)
	hook OnSelectMenuClick(playerid, buttonid, bool:cancelled)
	{
	    if(cancelled) { HideSelectMenu(playerid); return 1; }
	    switch(buttonid)
	    {
	        case BTN_SELECT_SIG: { ... }
	        case BTN_SELECT_ATR: { ... }
	        case BTN_SELECT_1:   { ... }
	        case BTN_SELECT_2:   { ... }
	    }
	    return 1;
	}
	```

	EJEMPLO DE USO (EditMenu):
	```pawn
	// Abrir menú
	ShowEditMenu(playerid);
	SetSelectEditTitle(playerid, "Editando Objeto");
	SetSelectEditCoord(playerid, 1.0, 2.0, 3.0);

	// Hookear el callback con y_hooks
	hook OnEditMenuClick(playerid, buttonid, bool:cancelled)
	{
	    if(cancelled) { HideEditMenu(playerid); return 1; }
	    switch(buttonid)
	    {
	        case BTN_EDIT_X:   { ... }
	        case BTN_EDIT_Y:   { ... }
	        case BTN_EDIT_Z:   { ... }
	        case BTN_EDIT_INC: { ... }
	        case BTN_EDIT_DEC: { ... }
	        case BTN_EDIT_1:   { ... }
	        case BTN_EDIT_2:   { ... }
	        case BTN_EDIT_3:   { ... }
	        case BTN_EDIT_4:   { ... }
	    }
	    return 1;
	}
	```

	NOTAS:
	- El include hookea OnGameModeInit, OnGameModeExit, OnPlayerConnect,
	  OnPlayerDisconnect, OnPlayerClickTextDraw y OnPlayerClickPlayerTextDraw
	  via ALS. Ningún sistema externo necesita hookearlos para este sistema.
	- cancelled=true se dispara cuando el jugador presiona ESC.
	- El ID de menú activo se expone como AndroidMenuActive[playerid] (solo lectura).
	- Múltiples sistemas pueden hookear OnSelectMenuClick / OnEditMenuClick
	  simultáneamente gracias a y_hooks; cada uno valida su propio estado interno.

	=====================================================
*/

#if defined _not_android_menu_included
	#endinput
#endif
#define _not_android_menu_included
#include <a_samp>

// NAMENU_HOOK_CALLBACKS supplies callbacks for y_hooks. NAMENU_USE_VA enables y_va formatting.

//  Configuración 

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
	Índices fijos de los PlayerTextDraws del SelectMenu.
	Se usan como valores en switch(buttonid) en los callbacks.

	[0] Título
	[1] Info
	[2] Botón <<< (ATR)
	[3] Botón >>> (SIG)
	[4] Botón 1
	[5] Botón 2
*/
#define BTN_SELECT_TITULO	(0)
#define BTN_SELECT_INFO		(1)
#define BTN_SELECT_ATR		(2)
#define BTN_SELECT_SIG		(3)
#define BTN_SELECT_1		(4)
#define BTN_SELECT_2		(5)

//  Constantes de botones: EditMenu 

/*
	Índices fijos de los PlayerTextDraws del EditMenu.
	Se usan como valores en switch(buttonid) en los callbacks.

	[0]  Título
	[1]  Info
	[2]  Coordenadas (display, no clickeable)
	[3]  Botón Eje X
	[4]  Botón Eje Y
	[5]  Botón Eje Z
	[6]  Botón + (INC)
	[7]  Botón - (DEC)
	[8]  Botón 1
	[9]  Botón 2
	[10] Botón 3
	[11] Botón 4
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

//  Identificadores de menú activo ?

#define ANDROID_MENU_NONE		(0)
#define ANDROID_MENU_SELECT		(1)
#define ANDROID_MENU_EDIT		(2)

//  Arrays internos 

// TextDraws globales (fondo de cada menú, uno por tipo)
static
	Text:NAMENU_GlobalTD_Select = Text:INVALID_TEXT_DRAW,
	Text:NAMENU_GlobalTD_Edit   = Text:INVALID_TEXT_DRAW;

// TextDraws por jugador
static
	PlayerText:SELECT_MENU_TD[MAX_PLAYERS][ANDROID_MENU_SELECT_TDCOUNT],
	PlayerText:EDIT_MENU_TD[MAX_PLAYERS][ANDROID_MENU_EDIT_TDCOUNT];

// ID del menú activo por jugador (ANDROID_MENU_NONE / SELECT / EDIT)
static NAMENU_ActiveMenu[MAX_PLAYERS];

// Macro de lectura pública del menú activo (solo lectura)
#define AndroidMenuActive[%0]	NAMENU_ActiveMenu[%0]

//  Macros de acceso interno a los TDs ?

#define _SMtd(%0,%1)	SELECT_MENU_TD[%0][%1]
#define _EMtd(%0,%1)	EDIT_MENU_TD[%0][%1]

//  Callbacks públicos (hookear con y_hooks en la gamemode) 

/*
	OnSelectMenuClick
	Se dispara cuando el jugador clickea un botón del SelectMenu
	o presiona ESC con el SelectMenu activo.

	Parámetros:
		playerid  - ID del jugador
		buttonid  - Constante BTN_SELECT_* del botón presionado (-1 si cancelled)
		cancelled - true si el jugador presionó ESC

	Hookear con y_hooks:
		hook OnSelectMenuClick(playerid, buttonid, bool:cancelled) { ... }
*/
forward OnSelectMenuClick(playerid, buttonid, bool:cancelled);
#if defined NAMENU_HOOK_CALLBACKS
public OnSelectMenuClick(playerid, buttonid, bool:cancelled)
{
	#pragma unused playerid, buttonid, cancelled
	return 1;
}
#endif

/*
	OnEditMenuClick
	Se dispara cuando el jugador clickea un botón del EditMenu
	o presiona ESC con el EditMenu activo.

	Parámetros:
		playerid  - ID del jugador
		buttonid  - Constante BTN_EDIT_* del botón presionado (-1 si cancelled)
		cancelled - true si el jugador presionó ESC

	Hookear con y_hooks:
		hook OnEditMenuClick(playerid, buttonid, bool:cancelled) { ... }
*/
forward OnEditMenuClick(playerid, buttonid, bool:cancelled);
#if defined NAMENU_HOOK_CALLBACKS
public OnEditMenuClick(playerid, buttonid, bool:cancelled)
{
	#pragma unused playerid, buttonid, cancelled
	return 1;
}
#endif

/**
 * >>> COLOCA AQUÍ TU ARTE ASCII DE "Hooks and internal interface" <<<
 */

//  Funciones internas de creación/destrucción ?

// Crea los dos TextDraws globales que sirven de fondo para cada menú.
// Llamado automáticamente desde OnGameModeInit.
// No recibe parámetros ni retorna valor útil.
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
// Llamado automáticamente desde OnGameModeExit.
// No recibe parámetros ni retorna valor útil.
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

// Crea todos los PlayerTextDraws del jugador para ambos menús (6 + 12 = 18 TDs).
// Los TDs quedan ocultos hasta que se llame ShowSelectMenu / ShowEditMenu.
// Llamado automáticamente desde OnPlayerConnect.
// Parámetros:
//   playerid - ID del jugador
static stock _SM_GetButtonIndex(playerid, PlayerText:clickedid)
{
	for(new i = 0; i < ANDROID_MENU_SELECT_TDCOUNT; i++)
	{
		if(clickedid == _SMtd(playerid, i)) return i;
	}
	return -1;
}

// Traduce un PlayerText:clickedid al índice BTN_EDIT_* correspondiente.
// Itera los TDs del EditMenu del jugador buscando coincidencia.
// Parámetros:
//   playerid  - ID del jugador
//   clickedid - PlayerText clickeado por el jugador
// Retorna: índice BTN_EDIT_* (0 a ANDROID_MENU_EDIT_TDCOUNT-1), o -1 si no pertenece al EditMenu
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
	// Inicializar arrays a INVALID. Los TDs se crean al abrir el menú.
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
	// Si el jugador se desconecta con un menú abierto, destruir sus TDs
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
// al callback del menú activo en ese momento (Select o Edit).
// Si no hay menú activo, pasa el evento al siguiente hook.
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

// Traduce el PlayerText:playertextid a un índice de botón (BTN_SELECT_* o BTN_EDIT_*)
// y despacha cancelled=false al callback del menú activo.
// Si el TD clickeado no pertenece al menú activo, pasa el evento al siguiente hook.
public OnPlayerClickPlayerTextDraw(playerid, PlayerText:playertextid)
{
	switch(NAMENU_ActiveMenu[playerid])
	{
		case ANDROID_MENU_SELECT:
		{
			new btn = _SM_GetButtonIndex(playerid, playertextid);
			if(btn == -1)
			{
				#if defined NAMENU_OnPlClickPlTD
					return NAMENU_OnPlClickPlTD(playerid, playertextid);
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
				#if defined NAMENU_OnPlClickPlTD
					return NAMENU_OnPlClickPlTD(playerid, playertextid);
				#else
					return 1;
				#endif
			}
			CallLocalFunction("OnEditMenuClick", "iii", playerid, btn, false);
			return 1;
		}
	}

	#if defined NAMENU_OnPlClickPlTD
		return NAMENU_OnPlClickPlTD(playerid, playertextid);
	#else
		return 1;
	#endif
}
#if defined _ALS_OnPlayerClickPlayerTD
	#undef OnPlayerClickPlayerTextDraw
#else
	#define _ALS_OnPlayerClickPlayerTD
#endif
#define OnPlayerClickPlayerTextDraw NAMENU_OnPlClickPlTD
#if defined NAMENU_OnPlClickPlTD
	forward NAMENU_OnPlClickPlTD(playerid, PlayerText:playertextid);
#endif

/**
 * >>> COLOCA AQUÍ TU ARTE ASCII DE "Interface" <<<
 */

//  SELECT MENU: Funciones públicas 

/*
	TextDrawFixedLatinoText
	Convierte caracteres latinos (áéíóúñ) a sus equivalentes en Windows-1252
	para evitar problemas de visualización en diálogos de SA-MP.

	Parámetros:
		text[] - Texto a convertir

	Retorna:
		String con los caracteres convertidos

	Ejemplo:
		new dialogtext[1024];
		format(dialogtext, sizeof(dialogtext), "¿Estás seguro de%s esto?", "\u00F3");
		TextDrawFixedLatinoText(dialogtext);
		ShowPlayerDialog(playerid, 0, DIALOG_STYLE_MSGBOX, "Confirmación", dialogtext, "Sí", "No");
*/
static stock TextDrawFixedLatinoText(const text[])
{
	new string[1024], size = min(strlen(text), 1023);
	for(new i; i < size; i++)
	{
		switch(text[i])
		{
			case '\x25':			string[i] = 0x25;
			case '\x26':			string[i] = 0x26;
			case '\xa1':			string[i] = 0x40;
			case '\xb0':			string[i] = 0x7C;
			case '\xc0':			string[i] = 0x80;
			case '\xc1':			string[i] = 0x81;
			case '\xc2':			string[i] = 0x82;
			case '\xc4',
			     '\xc3':			string[i] = 0x83;
			case '\xc7':			string[i] = 0x85;
			case '\xc8':			string[i] = 0x86;
			case '\xc9':			string[i] = 0x87;
			case '\xca':			string[i] = 0x88;
			case '\xcb':			string[i] = 0x89;
			case '\xcc':			string[i] = 0x8A;
			case '\xcd':			string[i] = 0x8B;
			case '\xce':			string[i] = 0x8C;
			case '\xcf':			string[i] = 0x8D;
			case '\xd2':			string[i] = 0x8E;
			case '\xd3':			string[i] = 0x8F;
			case '\xd4':			string[i] = 0x90;
			case '\xd6',
			     '\xd5':			string[i] = 0x91;
			case '\xd9':			string[i] = 0x92;
			case '\xda':			string[i] = 0x93;
			case '\xdb':			string[i] = 0x94;
			case '\xdc':			string[i] = 0x95;
			case '\xe0':			string[i] = 0x97;
			case '\xe1':			string[i] = 0x98;
			case '\xe2':			string[i] = 0x99;
			case '\xe4',
			     '\xe3':			string[i] = 0x9A;
			case '\xe7':			string[i] = 0x9C;
			case '\xe8':			string[i] = 0x9D;
			case '\xe9':			string[i] = 0x9E;
			case '\xea':			string[i] = 0x9F;
			case '\xeb':			string[i] = 0xA0;
			case '\xec':			string[i] = 0xA1;
			case '\xed':			string[i] = 0xA2;
			case '\xee':			string[i] = 0xA3;
			case '\xef':			string[i] = 0xA4;
			case '\xf2':			string[i] = 0xA5;
			case '\xf3':			string[i] = 0xA6;
			case '\xf4':			string[i] = 0xA7;
			case '\xf6',
			     '\xf5':			string[i] = 0xA8;
			case '\xf9':			string[i] = 0xA9;
			case '\xfa':			string[i] = 0xAA;
			case '\xfb':			string[i] = 0xAB;
			case '\xfc':			string[i] = 0xAC;
			case '\xd1':			string[i] = 0xAD;
			case '\xf1':			string[i] = 0xAE;
			case '\xbf':			string[i] = 0xAF;
			case '\x60':			string[i] = 0xB1;
			default:				string[i] = text[i];
		}
	}
	return string;
}

/*
	MouseSelectMenu
	Activa el modo clickeable (SelectTextDraw) y marca el SelectMenu como menú activo.
	Útil para re-activar el cursor sin volver a mostrar todos los TDs.

	Parámetros:
		playerid - ID del jugador

	Retorna:
		true siempre

	Ejemplo:
		MouseSelectMenu(playerid);
*/
stock MouseSelectMenu(playerid)
{
	if(!IsPlayerConnected(playerid) || SELECT_MENU_TD[playerid][0] == PlayerText:INVALID_TEXT_DRAW) return false;
	SelectTextDraw(playerid, COLOR_SELECT_TD);
	NAMENU_ActiveMenu[playerid] = ANDROID_MENU_SELECT;
	return true;
}

/*
	ShowSelectMenu
	Crea los PlayerTextDraws del SelectMenu para este jugador, los muestra
	junto al fondo global y activa el cursor.
	Los TDs se crean aquí para ahorrar IDs cuando el menú no está activo.

	Parámetros:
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
	if(NAMENU_ActiveMenu[playerid] == ANDROID_MENU_SELECT) return MouseSelectMenu(playerid);
	if(NAMENU_ActiveMenu[playerid] != ANDROID_MENU_NONE) HideEditMenu(playerid);
	// Destruir si por alguna razón ya existían (seguridad)
	for(new i = 0; i < ANDROID_MENU_SELECT_TDCOUNT; i++)
	{
		if(SELECT_MENU_TD[playerid][i] != PlayerText:INVALID_TEXT_DRAW)
		{
			PlayerTextDrawDestroy(playerid, SELECT_MENU_TD[playerid][i]);
			SELECT_MENU_TD[playerid][i] = PlayerText:INVALID_TEXT_DRAW;
		}
	}

	// [0] Título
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

	// [2] Botón <<< (ATR)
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

	// [3] Botón >>> (SIG)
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

	// [4] Botón 1
	SELECT_MENU_TD[playerid][4] = CreatePlayerTextDraw(playerid, 275.000, 372.000, "~g~~h~Comprar");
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

	// [5] Botón 2
	SELECT_MENU_TD[playerid][5] = CreatePlayerTextDraw(playerid, 365.000, 372.000, "~r~~h~Salir");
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
	la próxima llamada a ShowSelectMenu.

	Parámetros:
		playerid - ID del jugador

	Retorna:
		true siempre

	Ejemplo:
		HideSelectMenu(playerid);
*/
stock HideSelectMenu(playerid)
{
	if(playerid < 0 || playerid >= MAX_PLAYERS || NAMENU_ActiveMenu[playerid] != ANDROID_MENU_SELECT) return false;
	NAMENU_ActiveMenu[playerid] = ANDROID_MENU_NONE;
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

	return true;
}

/*
	SetSelectMenuTitle
	Cambia el texto del título del SelectMenu.
	Soporta formato tipo printf y códigos de color SA-MP.

	Parámetros:
		playerid - ID del jugador
		form[]   - Cadena de formato (soporta %d, %s, %f, ~r~, ~y~, ~n~, etc.)
		va_args  - Argumentos variables para el formato

	Retorna:
		true siempre

	Ejemplo:
		SetSelectMenuTitle(playerid, "Comprando Auto~n~~y~%s", nombreAuto);
*/
#if defined NAMENU_USE_VA
stock SetSelectMenuTitle(playerid, const form[], va_args<>)
#else
stock SetSelectMenuTitle(playerid, const form[])
#endif
{
	if(!IsPlayerConnected(playerid) || _SMtd(playerid, BTN_SELECT_TITULO) == PlayerText:INVALID_TEXT_DRAW) return false;
	#if defined NAMENU_USE_VA
		new string[256];
		format(string, sizeof string, form, va_start<2>);
	#else
		new string[256];
		strmid(string, form, 0, sizeof string - 1);
	#endif
	PlayerTextDrawSetString(playerid, _SMtd(playerid, BTN_SELECT_TITULO), TextDrawFixedLatinoText(string));
	return true;
}

/*
	SetSelectMenuInfo
	Cambia el texto de información del SelectMenu.
	Soporta formato tipo printf y códigos de color SA-MP.

	Parámetros:
		playerid - ID del jugador
		form[]   - Cadena de formato
		va_args  - Argumentos variables para el formato

	Retorna:
		true siempre

	Ejemplo:
		SetSelectMenuInfo(playerid, "Precio: $%d", precio);
*/
#if defined NAMENU_USE_VA
stock SetSelectMenuInfo(playerid, const form[], va_args<>)
#else
stock SetSelectMenuInfo(playerid, const form[])
#endif
{
	if(!IsPlayerConnected(playerid) || _SMtd(playerid, BTN_SELECT_INFO) == PlayerText:INVALID_TEXT_DRAW) return false;
	#if defined NAMENU_USE_VA
		new string[256];
		format(string, sizeof string, form, va_start<2>);
	#else
		new string[256];
		strmid(string, form, 0, sizeof string - 1);
	#endif
	PlayerTextDrawSetString(playerid, _SMtd(playerid, BTN_SELECT_INFO), TextDrawFixedLatinoText(string));
	return true;
}

/*
	SetSelectMenuButton1 / SetSelectMenuButton2
	Cambia el texto de los botones de acción del SelectMenu.
	Soporta formato tipo printf y códigos de color SA-MP.

	Parámetros:
		playerid - ID del jugador
		form[]   - Cadena de formato (máximo 16 chars)
		va_args  - Argumentos variables para el formato

	Retorna:
		true siempre

	Ejemplo:
		SetSelectMenuButton1(playerid, "~g~~h~Comprar");
		SetSelectMenuButton2(playerid, "~r~~h~Salir");
*/
#if defined NAMENU_USE_VA
stock SetSelectMenuButton1(playerid, const form[], va_args<>)
#else
stock SetSelectMenuButton1(playerid, const form[])
#endif
{
	if(!IsPlayerConnected(playerid) || _SMtd(playerid, BTN_SELECT_1) == PlayerText:INVALID_TEXT_DRAW) return false;
	#if defined NAMENU_USE_VA
		new string[256];
		format(string, sizeof string, form, va_start<2>);
	#else
		new string[256];
		strmid(string, form, 0, sizeof string - 1);
	#endif
	PlayerTextDrawSetString(playerid, _SMtd(playerid, BTN_SELECT_1), TextDrawFixedLatinoText(string));
	return true;
}

#if defined NAMENU_USE_VA
stock SetSelectMenuButton2(playerid, const form[], va_args<>)
#else
stock SetSelectMenuButton2(playerid, const form[])
#endif
{
	if(!IsPlayerConnected(playerid) || _SMtd(playerid, BTN_SELECT_2) == PlayerText:INVALID_TEXT_DRAW) return false;
	#if defined NAMENU_USE_VA
		new string[256];
		format(string, sizeof string, form, va_start<2>);
	#else
		new string[256];
		strmid(string, form, 0, sizeof string - 1);
	#endif
	PlayerTextDrawSetString(playerid, _SMtd(playerid, BTN_SELECT_2), TextDrawFixedLatinoText(string));
	return true;
}

//  EDIT MENU: Funciones públicas ?

/*
	MouseEditMenu
	Activa el modo clickeable (SelectTextDraw) y marca el EditMenu como menú activo.
	Útil para re-activar el cursor sin volver a mostrar todos los TDs.

	Parámetros:
		playerid - ID del jugador

	Retorna:
		true siempre

	Ejemplo:
		MouseEditMenu(playerid);
*/
stock MouseEditMenu(playerid)
{
	if(!IsPlayerConnected(playerid) || EDIT_MENU_TD[playerid][0] == PlayerText:INVALID_TEXT_DRAW) return false;
	SelectTextDraw(playerid, COLOR_SELECT_TD);
	NAMENU_ActiveMenu[playerid] = ANDROID_MENU_EDIT;
	return true;
}

/*
	ShowEditMenu
	Crea los PlayerTextDraws del EditMenu para este jugador, los muestra
	junto al fondo global y activa el cursor.
	Los TDs se crean aquí para ahorrar IDs cuando el menú no está activo.

	Parámetros:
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
	if(NAMENU_ActiveMenu[playerid] == ANDROID_MENU_EDIT) return MouseEditMenu(playerid);
	if(NAMENU_ActiveMenu[playerid] != ANDROID_MENU_NONE) HideSelectMenu(playerid);
	// Destruir si por alguna razón ya existían (seguridad)
	for(new i = 0; i < ANDROID_MENU_EDIT_TDCOUNT; i++)
	{
		if(EDIT_MENU_TD[playerid][i] != PlayerText:INVALID_TEXT_DRAW)
		{
			PlayerTextDrawDestroy(playerid, EDIT_MENU_TD[playerid][i]);
			EDIT_MENU_TD[playerid][i] = PlayerText:INVALID_TEXT_DRAW;
		}
	}

	// [0] Título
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

	// [8] Botón 1
	EDIT_MENU_TD[playerid][8] = CreatePlayerTextDraw(playerid, 515.000, 320.000, "Edit. Rotacion");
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

	// [9] Botón 2
	EDIT_MENU_TD[playerid][9] = CreatePlayerTextDraw(playerid, 597.500, 300.000, "Guardar");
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

	// [10] Botón 3
	EDIT_MENU_TD[playerid][10] = CreatePlayerTextDraw(playerid, 515.000, 300.000, "C. Camara");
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

	// [11] Botón 4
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
	la próxima llamada a ShowEditMenu.

	Parámetros:
		playerid - ID del jugador

	Retorna:
		true siempre

	Ejemplo:
		HideEditMenu(playerid);
*/
stock HideEditMenu(playerid)
{
	if(playerid < 0 || playerid >= MAX_PLAYERS || NAMENU_ActiveMenu[playerid] != ANDROID_MENU_EDIT) return false;
	NAMENU_ActiveMenu[playerid] = ANDROID_MENU_NONE;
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

	return true;
}

/*
	SetSelectEditTitle
	Cambia el título del EditMenu.
	Soporta formato tipo printf y códigos de color SA-MP.

	Parámetros:
		playerid - ID del jugador
		form[]   - Cadena de formato (máximo 64 chars)
		va_args  - Argumentos variables para el formato

	Retorna:
		true siempre

	Ejemplo:
		SetSelectEditTitle(playerid, "Editando: ~y~%s", nombreObjeto);
*/
#if defined NAMENU_USE_VA
stock SetSelectEditTitle(playerid, const form[], va_args<>)
#else
stock SetSelectEditTitle(playerid, const form[])
#endif
{
	if(!IsPlayerConnected(playerid) || _EMtd(playerid, BTN_EDIT_TITULO) == PlayerText:INVALID_TEXT_DRAW) return false;
	#if defined NAMENU_USE_VA
		new string[256];
		format(string, sizeof string, form, va_start<2>);
	#else
		new string[256];
		strmid(string, form, 0, sizeof string - 1);
	#endif
	PlayerTextDrawSetString(playerid, _EMtd(playerid, BTN_EDIT_TITULO), TextDrawFixedLatinoText(string));
	return true;
}

/*
	SetSelectEditInfo
	Cambia el texto de información del EditMenu.
	Soporta formato tipo printf y códigos de color SA-MP.

	Parámetros:
		playerid - ID del jugador
		form[]   - Cadena de formato (máximo 128 chars)
		va_args  - Argumentos variables para el formato

	Retorna:
		true siempre

	Ejemplo:
		SetSelectEditInfo(playerid, "Editando: ~g~~h~Posicion ~w~- Eje: ~b~~h~X ~w~- Original: ~y~%.2f", valorOriginal);
*/
#if defined NAMENU_USE_VA
stock SetSelectEditInfo(playerid, const form[], va_args<>)
#else
stock SetSelectEditInfo(playerid, const form[])
#endif
{
	if(!IsPlayerConnected(playerid) || _EMtd(playerid, BTN_EDIT_INFO) == PlayerText:INVALID_TEXT_DRAW) return false;
	#if defined NAMENU_USE_VA
		new string[256];
		format(string, sizeof string, form, va_start<2>);
	#else
		new string[256];
		strmid(string, form, 0, sizeof string - 1);
	#endif
	PlayerTextDrawSetString(playerid, _EMtd(playerid, BTN_EDIT_INFO), TextDrawFixedLatinoText(string));
	return true;
}

/*
	SetSelectEditCoord
	Actualiza el display de coordenadas X/Y/Z del EditMenu con colores por eje.

	Parámetros:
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
	new string[128];
	format(string, sizeof(string), "~b~~h~X~w~: %.2f - ~r~~h~Y~w~: %.2f - ~g~~h~Z~w~: %.2f", x, y, z);
	PlayerTextDrawSetString(playerid, _EMtd(playerid, BTN_EDIT_COORD), string);
	return true;
}

/*
	SetSelectEditButton1 / SetSelectEditButton2 / SetSelectEditButton3 / SetSelectEditButton4
	Cambia el texto de los botones de acción del EditMenu y los muestra.
	Soporta formato tipo printf y códigos de color SA-MP.

	Parámetros:
		playerid - ID del jugador
		form[]   - Cadena de formato (máximo 16 chars)
		va_args  - Argumentos variables para el formato

	Retorna:
		true siempre

	Ejemplo:
		SetSelectEditButton1(playerid, "Edit. Rot.");
		SetSelectEditButton2(playerid, "~g~Guardar");
		SetSelectEditButton3(playerid, "Camara");
		SetSelectEditButton4(playerid, "~r~Salir");
*/
#if defined NAMENU_USE_VA
stock SetSelectEditButton1(playerid, const form[], va_args<>)
#else
stock SetSelectEditButton1(playerid, const form[])
#endif
{
	if(!IsPlayerConnected(playerid) || _EMtd(playerid, BTN_EDIT_1) == PlayerText:INVALID_TEXT_DRAW) return false;
	#if defined NAMENU_USE_VA
		new string[256];
		format(string, sizeof string, form, va_start<2>);
	#else
		new string[256];
		strmid(string, form, 0, sizeof string - 1);
	#endif
	PlayerTextDrawSetString(playerid, _EMtd(playerid, BTN_EDIT_1), TextDrawFixedLatinoText(string));
	PlayerTextDrawShow(playerid, _EMtd(playerid, BTN_EDIT_1));
	return true;
}

#if defined NAMENU_USE_VA
stock SetSelectEditButton2(playerid, const form[], va_args<>)
#else
stock SetSelectEditButton2(playerid, const form[])
#endif
{
	if(!IsPlayerConnected(playerid) || _EMtd(playerid, BTN_EDIT_2) == PlayerText:INVALID_TEXT_DRAW) return false;
	#if defined NAMENU_USE_VA
		new string[256];
		format(string, sizeof string, form, va_start<2>);
	#else
		new string[256];
		strmid(string, form, 0, sizeof string - 1);
	#endif
	PlayerTextDrawSetString(playerid, _EMtd(playerid, BTN_EDIT_2), TextDrawFixedLatinoText(string));
	PlayerTextDrawShow(playerid, _EMtd(playerid, BTN_EDIT_2));
	return true;
}

#if defined NAMENU_USE_VA
stock SetSelectEditButton3(playerid, const form[], va_args<>)
#else
stock SetSelectEditButton3(playerid, const form[])
#endif
{
	if(!IsPlayerConnected(playerid) || _EMtd(playerid, BTN_EDIT_3) == PlayerText:INVALID_TEXT_DRAW) return false;
	#if defined NAMENU_USE_VA
		new string[256];
		format(string, sizeof string, form, va_start<2>);
	#else
		new string[256];
		strmid(string, form, 0, sizeof string - 1);
	#endif
	PlayerTextDrawSetString(playerid, _EMtd(playerid, BTN_EDIT_3), TextDrawFixedLatinoText(string));
	PlayerTextDrawShow(playerid, _EMtd(playerid, BTN_EDIT_3));
	return true;
}

#if defined NAMENU_USE_VA
stock SetSelectEditButton4(playerid, const form[], va_args<>)
#else
stock SetSelectEditButton4(playerid, const form[])
#endif
{
	if(!IsPlayerConnected(playerid) || _EMtd(playerid, BTN_EDIT_4) == PlayerText:INVALID_TEXT_DRAW) return false;
	#if defined NAMENU_USE_VA
		new string[256];
		format(string, sizeof string, form, va_start<2>);
	#else
		new string[256];
		strmid(string, form, 0, sizeof string - 1);
	#endif
	PlayerTextDrawSetString(playerid, _EMtd(playerid, BTN_EDIT_4), TextDrawFixedLatinoText(string));
	PlayerTextDrawShow(playerid, _EMtd(playerid, BTN_EDIT_4));
	return true;
}

/*
	GetSelectEditEje
	Retorna la cadena con el código de color SA-MP del eje solicitado.

	Parámetros:
		ejeid - Índice del eje: 0 = X (azul), 1 = Y (rojo), 2 = Z (verde)

	Retorna:
		String con el código de color y la letra del eje (ej: "~b~~h~X")
		String vacío si ejeid está fuera de rango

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
