/*
WIIU_FORGE_LEFT_OUT.C

The one call into Forge's AI packs (the game's port/linux/game/
forge_ai_tags.c, left out on the consoles: HALO_CONSOLE_NO_FORGE) that a
part built here keeps: the Shadowrun mode's campaign list asks whether a
map is there (shadowrun_mode.c). The Wii U's linker drops forge.c's own
calls, so only this one is answered, as a game with no AI packs would. As
on the Xbox 360 (warthog-360's port/xbox360/game/x360_forge_left_out.c).
*/

#include "cseries.h"
#include "halo_port_features.h"
#include "forge_ai_tags.h"

#ifdef HALO_CONSOLE_NO_FORGE

boolean forge_ai_tags_map_readable(char const *map)
{
	(void)map;
	return FALSE;
}

#endif
