Minecraft
=========

``Minecraft`` (``src/client/Minecraft.h``, ``src/client/Minecraft.cpp``,
4688 lines) is the application object. It owns the display, the resource
engine, the settings, the current world and player set, the screen stack and
the main loop. It is the C++ equivalent of the merged
``net.minecraft.client.Minecraft`` + ``MinecraftImpl`` of the Java client.

Entry points
------------

Every platform ``main`` ends in the same call:

- PC: ``src/pc/Main.cpp`` - initializes SDL, sets the requested render backend
  and GL samples, loads the username (``username.txt`` next to the executable,
  or ``argv[1]``), then ``Minecraft::start(&username, &auth)``.
- PS2: ``src/ps2/main_ps2.cpp``.
- Wii: ``src/wii/main_wii.cpp``.
- Xbox: ``src/xbox/main_xbox.cpp``.

``Minecraft::start`` allocates the object with the platform's initial window
size (``ClientPlatformPolicy::initialWidth/Height``), creates the ``Session``
and calls ``run()``; the object is deleted when the loop ends.

Lifecycle
---------

``Minecraft::run()``
    Sets ``running``, initializes the Xbox watchdog, calls ``startGame()``
    inside a try/catch (a throw goes to ``onMinecraftCrash``), then enters the
    frame loop.

``startGame()``
    Creates the display (``lwjgl::Display``), initializes GL textures, opens
    the data directory (``ClientPlatformPolicy::minecraftDirectory``), builds
    the save converter (``AnvilSaveConverter``), loads ``GameSettings``
    (applying platform defaults through
    ``ClientPlatformPolicy::applyGameSettingsDefaults``), the texture pack
    list, ``RenderEngine``, the font renderers, the colorizers, sounds,
    language, and finally the starting screen (main menu / legacy startup
    through ``LegacyStartup::run``).

The frame loop
--------------

Each iteration of ``while (running)`` in ``run()``:

1. Marks the frame for the client profiler and the streaming frame budget,
   clears the bounding-box pool and reinitializes ``Vec3D``'s thread-local
   scratch.
2. Handles a close request from the platform display.
3. Advances ``Timer`` (``timer->updateTimer()``); while paused with a world the
   partial tick is frozen.
4. Runs ``runTick()`` once per elapsed tick (0..N per frame).
5. Drains world lighting (``World::updatingLighting``) with a bounded budget.
6. Updates the display (buffer swap), accumulating the CPU/GPU frame split
   shown on F3.
7. Renders the world (``RenderGlobal``/``EntityRenderer``) and the current
   screen unless ``skipRenderWorld``; the GUI is drawn on top.
8. Records frame/tick times in the static ring buffers and updates the debug
   string once a second.

Tick
----

``runTick()`` is the simulated tick. In order, it:

- flushes a pending settings save and ticks Discord Rich Presence on PC;
- runs the platform test autopilots when compiled in (``XBOX_AUTOPILOT``);
- processes the input queues: mouse events go to the current screen or to the
  in-game mouse helper, keyboard events go to ``KeyBinding`` state, the
  current screen (``keyTyped``), or the in-game handlers (inventory key,
  hotbar digits, F5/F3/F11 shortcuts, fog toggle);
- ticks the local player(s) and the world(s) (``theWorld->tick()``,
  ``updateEntities``);
- ticks GUI screens (``currentScreen->updateScreen()``), the sound manager,
  music, effects, and the mod manager (``ModManager::onTick()``);
- handles the multiplayer connection read queue.

Split screen uses two screen contexts. ``displayGuiScreen`` /
``currentScreen`` always refer to the player whose context is active;
``enterPlayer2Context()`` swaps in player 2's screen, owned-screen list,
player pointer, ``objectMouseOver`` and menu controller, so every existing
screen class works unchanged for player 2.

Worlds and players
------------------

- ``startWorld(...)`` has four overloads. It prepares the save format, the
  world settings, and either loads a local world or joins a server
  (``WorldClient`` over ``NetClientHandler``).
- ``changeWorld(World*, name, EntityPlayerSP*)`` is the single funnel for
  entering, leaving and transferring worlds (single-player, multiplayer
  join/leave, dimension changes through ``usePortal``). It stops sounds,
  closes screens, saves the old world when appropriate, swaps
  ``theWorld``/``thePlayer``, and queues the old world in ``worldsToDelete``
  instead of deleting it on the spot (packet handling may call it while the
  world is on the tick stack).
- ``respawn()`` recycles the local player in a new dimension; replaced
  players are remembered in ``retiredLocalPlayers`` so an abandoned world
  cannot delete them twice.
- ``flushDeferredPlayers()`` runs the queued player/world destruction at a
  safe point.

Screens
-------

``displayGuiScreen(GuiScreen*)`` sets ``currentScreen`` (never null for the
game: a null request becomes the main menu or the game-over screen when
appropriate), calls ``onGuiClosed`` on the old one, releases the virtual
keyboard focus, and tracks every screen in ``ownedGuiScreens``.
``scheduleGuiScreenDeletion`` / ``guiScreensToDelete`` implement deferred
free, because deleting a screen inside its own event handler is unsafe;
``purgeOwnedGuiScreens`` frees the abandoned ones at the top of the tick.

Resources
---------

``installResource(name, file)`` and ``refreshResources()`` feed
``RenderEngine`` from the texture pack list; ``forceReload()`` rebuilds the
resource set. ``preloadWorld()`` warms terrain textures before a world starts
(the radius is ``PLATFORM_PRELOAD_RADIUS_BLOCKS`` unless overridden).

Shutdown
--------

``shutdown()`` stops the loop; ``shutdownMinecraftApplet()`` flushes pending
settings, syncs statistics, shuts down Discord Rich Presence (PC), leaves the
world, frees the deferred players/worlds and the screens, saves, and tears down
the sound and display. On some platforms the process exit is delayed until the
network section releases its references (``NetCodeSection::holdForExit``).

Debug and diagnostics
---------------------

``getDebugLine1..4()`` provide the F3 text (memory, chunk updates, entities,
position and performance impactors); the overlay layout itself lives in
``GuiIngame::renderDebugOverlay``. ``cpuUsagePercent``/``gpuUsagePercent`` are
the frame-time split around the buffer swap. ``mc_log_level`` controls the
``MC_LOG_*`` output.
