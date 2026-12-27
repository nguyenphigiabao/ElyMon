ELYMON @VERSION@ (Windows x64)
===========================

ELYMON is a 2D top-down open-world survival RPG. Explore six biomes that shift
over time, gather resources, craft tools, build a camp, tame and evolve elemental
pets, fight bosses and Celestials, and fill your Bestiary.


HOW TO START
------------
1. Extract the whole ZIP to any folder (for example your Desktop or Documents).
   Do not run the game from inside the ZIP window.
2. Open the extracted folder and double-click ELYMON.exe.
3. Choose New Game, pick a starter pet, type a name and play.

Nothing needs to be installed. Keep ELYMON.exe next to the "data" and "assets"
folders and the .dll files; the game will not start without them.

If Windows SmartScreen says "Windows protected your PC", click "More info" and
then "Run anyway". The game is not code-signed.


SYSTEM REQUIREMENTS
-------------------
- Windows 10 or Windows 11, 64-bit
- A graphics card / driver with OpenGL 3.3 support
- About 700 MB of video memory
- About 2.5 GB of free RAM
- About 50 MB of free disk space


CONTROLS
--------
WASD ............... Move
Shift .............. Sprint
Left mouse ......... Use the item in hand (gather, attack, eat, shoot the bow);
                     hold it to charge a Shop weapon
1 - 9 .............. Select a hotbar slot (or click it)
Right mouse ........ Command your pet (move / attack)
Space .............. Recall your pet
Q / E / F / R ...... Pet skills (R is the Ultimate)
Ctrl + Q/E/F/R ..... Spend a Skill Point on that skill
Left Ctrl (tap) .... Ride a Mythical pet that wears a Saddle / get off
Tab ................ Inventory
C .................. Crafting
B .................. Build menu (Spike, Wall, Windmill, Storage Chest)
P .................. Pet Collection
J .................. Quest Journal
L .................. Bestiary
G .................. Open a nearby Storage Chest, use a boss altar, feed Meat
                     to your pet
E or G ............. Talk to a nearby NPC
M .................. World Map (left click sets a waypoint, wheel zooms)
Esc ................ Pause menu / close windows
F11 ................ Fullscreen on / off

The Shop opens with the button next to the minimap.
Keys can be changed in Settings > Advanced: Key Bindings.


SAVING
------
- The game auto-saves every 60 seconds of play.
- Pause menu (Esc): "Save Game" and "Save & Return to Menu".
- Closing the window during a run also saves.
- Main Menu > Continue loads your game.
- There is one save slot. Starting a New Game asks before replacing it.
- Dying applies the death penalty (Level 1; inventory, worn armour and Gold lost;
  your pets, buildings and chests are kept) and saves right away.

Save files are stored in:
    %LOCALAPPDATA%\ELYMON\
(paste that into the Explorer address bar to open it). "slot1.json" is your
save, "slot1.json.bak" the previous good one. Deleting that folder resets the game.

Settings (volume, fullscreen, UI scale...) are stored in the "saves" folder next
to ELYMON.exe. If the game is extracted to a read-only place such as
"Program Files", settings cannot be kept; extract it to a normal folder instead.


DISCORD
-------
When the Discord desktop app is running, your Discord profile shows what you are
doing in ELYMON (biome, level, pet, boss). Turn it off in Settings > General >
"Discord Rich Presence". No login is needed, and the game does not store any
Discord data.


TROUBLESHOOTING
---------------
- The game does not start / a DLL is missing: extract the whole ZIP again and
  run ELYMON.exe from the extracted folder.
- Black window or crash at start: update your graphics driver.
- Low frame rate on a laptop: plug in the charger (Windows limits the speed on
  battery), then lower VFX Quality in Settings and Graphics Quality in
  Settings > Lighting & Weather.


CREDITS AND LICENSES
--------------------
ELYMON (c) 2026 the ELYMON project owner. All rights reserved.
Please do not redistribute or sell it.

Pets, creatures, icons, effects and sound effects were made for ELYMON (the sound
effects are synthesized by the game). The user interface uses the Segoe UI font
installed with Windows.

Music: "Battle Theme A" by The Cynic Project (cynicmusic.com). "Town Theme RPG" and
"Boss Battle Music" belong to their authors.

ELYMON uses third-party open-source software. See the LICENSES folder and
LICENSES\THIRD_PARTY_NOTICES.txt for their licenses.
