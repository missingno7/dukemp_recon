#!/bin/bash
# Start on a handheld with PortMaster. Not tried on a device yet: port/docs/PLATFORMS.md
XDG_DATA_HOME=${XDG_DATA_HOME:-$HOME/.local/share}
if [ -d "/opt/system/Tools/PortMaster/" ]; then
    controlfolder="/opt/system/Tools/PortMaster"
elif [ -d "/opt/tools/PortMaster/" ]; then
    controlfolder="/opt/tools/PortMaster"
elif [ -d "$XDG_DATA_HOME/PortMaster/" ]; then
    controlfolder="$XDG_DATA_HOME/PortMaster"
else
    controlfolder="/roms/ports/PortMaster"
fi
source "$controlfolder/control.txt"
[ -f "$controlfolder/mod_${CFW_NAME}.txt" ] && source "$controlfolder/mod_${CFW_NAME}.txt"
get_controls

GAMEDIR="/$directory/ports/dukemp"
cd "$GAMEDIR" || exit 1
exec > >(tee "$GAMEDIR/log.txt") 2>&1
mkdir -p "$GAMEDIR/conf"
export DUKEMP_DATA="$GAMEDIR/gamedata" DUKEMP_HOME="$GAMEDIR/conf"
export SDL_GAMECONTROLLERCONFIG="$sdl_controllerconfig"

$ESUDO chmod +x "$GAMEDIR/dukemp"
$GPTOKEYB "dukemp" &    # only for the keys that end a port; the program reads the controls itself
pm_platform_helper "$GAMEDIR/dukemp"
"$GAMEDIR/dukemp"
pm_finish
