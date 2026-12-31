Input
=====

``src/xbox/input`` reads the Xbox controller through XInput and maps it onto
the LWJGL keyboard/mouse event queues the game already understands. The split
is the same as on PS2: a pad reader, a mapper and the platform snapshot.

Pad
---

``XboxPad`` (``XboxPad.h``/``.cpp``) produces a normalized
``XboxPadSnapshot``: ``connected``, two stick pairs (-1..1, Y down positive),
and ``held``/``pressed``/``released`` bitmasks over ``XboxPadButton``
(D-pad, Start, Back, thumb clicks, A/B/X/Y, Black/White, LT/RT - analog
triggers become digital bits).

- ``initialize()`` runs ``XInitDevices`` and opens whatever is plugged in;
  safe to call more than once.
- ``poll()`` reads the controllers once per frame and handles insertion and
  removal.
- Player 1 is the first connected controller, whatever port it is in.

``XboxPadKeyCodes`` maps the buttons to the game's key codes.

Front end
---------

``XboxInput`` (``XboxInput.h``/``.cpp``):

- ``initialize()`` sets the pad up.
- ``poll(inMenu, specializedMenuNavigation)`` runs once per frame. ``inMenu``
  selects the menu mapping and makes stick/D-pad drive an absolute cursor
  instead of gameplay movement; ``specializedMenuNavigation`` is the current
  screen's own request (``GuiScreen::usesSpecializedMenuNavigation``) to be
  driven by directional navigation rather than the pointer.
- ``setMenuCursor(x, y)`` places the menu cursor absolutely (container slot
  navigation).
- ``applyDeadzone(value)`` shapes the sticks (dead zone 0.05..0.35).
- Combo requests, consumed by the mods: Back + D-pad (save waypoint,
  waypoint manager, zoom, minimap options), Back + Y (Village Locator) and
  Back + X (admin mode menu), per player.

``src/xbox/lwjgl/Display_xbox.cpp`` polls the input every frame, with the
``inMenu``/``specializedMenuNavigation`` flags taken from the current screen,
and feeds the LWJGL shims (``Keyboard_xbox.cpp``, ``Mouse_xbox.cpp``).

Keyboard and mouse
------------------

The Xbox has no desktop keyboard or mouse; the shims expose the pad-derived
events (menu cursor as mouse, buttons as keys). Text entry uses the virtual
keyboard of the game UI.
