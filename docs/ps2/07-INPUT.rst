Input
=====

``src/ps2/input`` turns the DualShock (and USB input) into the platform
snapshots the UI and game consume: ``PlatformTextInputSnapshot``,
``PlatformGamepadSnapshot`` and the LWJGL keyboard/mouse events.

Facade
------

``Ps2Input`` (``Ps2Input.h``):

- ``initialize()`` / ``waitUntilReady()`` - pad driver startup (ROM module
  ``Pad`` ensured through ``Ps2Iop``).
- ``poll(inMenu, specializedMenuNavigation)`` - called once per frame. The
  two flags select the mapping: menu navigation versus gameplay, and whether
  the current screen asked for directional navigation instead of a pointer
  (``usesSpecializedMenuNavigation``).
- ``setMenuCursor(x, y)`` - places the simulated menu cursor at an absolute
  framebuffer position. The container-slot navigator uses it to step between
  inventory slots; elsewhere the D-pad/left stick move the cursor normally.

Components
----------

- ``Ps2PadRuntime``/``Ps2PadState`` - pad connection and button state.
- ``Ps2InputMapper`` - maps pad buttons/axes to the game's logical actions and
  to ``PLATFORM_TEXT_*`` menu actions.
- ``Ps2PadKeyCodes`` - button-to-key-code table.
- ``Ps2AnalogFilter`` - dead zone/response shaping for the sticks.
- ``Ps2Pointer`` - menu pointer position and clamping.
- ``Ps2UsbInput`` - USB keyboard/mouse support.

The default DualShock layout on PS2 follows the Xbox button layout: Cross
jump, Circle drop, Triangle inventory, Square crafting, R2 attack, L2 use,
L1/R1 hotbar, L3 sneak, R3 camera.

LWJGL shims
-----------

``src/ps2/lwjgl`` implements the LWJGL subset for the port:

- ``Keyboard_ps2.cpp`` - key state and event queue fed from the pad/USB input.
- ``Mouse_ps2.cpp`` - mouse/cursor events.
- ``Display_ps2.cpp`` - display size and message polling (pad), buffer swap
  through gsKit.

``platform/InputBackend_PS2.cpp`` produces the cross-platform snapshots
(``src/platform/Input.h``) from the same state, including the pointer
rectangle used by the menu cursor.
