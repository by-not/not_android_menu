#include <a_samp>
#include "not_android_menu.inc"

main() {}

public OnPlayerSpawn(playerid)
{
	ShowSelectMenu(playerid);
	SetSelectMenuTitle(playerid, "Shop v2");
	SetSelectMenuInfo(playerid, "Item #2");
	SetSelectMenuButton1(playerid, "~g~Buy");
	SetSelectMenuButton2(playerid, "~r~Exit");
	MouseSelectMenu(playerid);
	if(GetPlayerAndroidMenu(playerid) == ANDROID_MENU_SELECT) HideSelectMenu(playerid);

	ShowEditMenu(playerid);
	SetSelectEditTitle(playerid, "Edit Object v2");
	SetSelectEditInfo(playerid, GetSelectEditAxis(0));
	SetSelectEditCoord(playerid, 1.0, 2.0, 3.0);
	SetSelectEditButton1(playerid, "Rot");
	SetSelectEditButton2(playerid, "Save");
	SetSelectEditButton3(playerid, "Cam");
	SetSelectEditButton4(playerid, "Exit");
	MouseEditMenu(playerid);
	HideEditMenu(playerid);
	return 1;
}

public OnSelectMenuClick(playerid, buttonid, bool:cancelled)
{
	#pragma unused playerid, buttonid, cancelled
	return 1;
}

public OnEditMenuClick(playerid, buttonid, bool:cancelled)
{
	#pragma unused playerid, buttonid, cancelled
	return 1;
}
