Input
=====

``src/wii/input`` owns the libogc controller lifecycle and translates it into
the platform snapshots used by the game and UI.

Lifecycle
---------

``WiiInput`` (``WiiInput.h``/``.cpp``):

- ``initialize(pointerWidth, pointerHeight)`` - ``WPAD_Init()``,
  ``PAD_Init()``, ``WPAD_SetDataFormat(WPAD_CHAN_ALL,
  WPAD_FMT_BTNS_ACC_IR)`` and the IR virtual resolution
  (``WPAD_SetVRes``). Safe to call repeatedly.
- ``setPointerResolution(width, height)`` - matches the IR pointer to the
  current framebuffer size.
- ``poll(inMenu, specializedMenuNavigation)`` - scans the GameCube pads
  (``PAD_ScanPads``) and Wii Remotes (``WPAD_ScanPads``), then calls
  ``wiiPadPoll`` with both flags. ``inMenu`` selects the menu mapping and
  makes the IR pointer an absolute cursor instead of a turn rate;
  ``specializedMenuNavigation`` is the current screen's request to be driven
  by directional navigation rather than the pointer.
- ``shutdown()`` - ``WPAD_Shutdown``.
- ``waitForHome()`` - crash-safe path: brings the Wiimote stack up if normal
  initialization never ran and blocks until HOME is pressed.

Components
----------

- ``WiiRemote`` - Wiimote data and extension handling.
- ``WiiPadPoll``/``WiiPadState``/``WiiPadKeyCodes`` - per-frame pad state and
  key-code mapping shared by the Wii Remote and the GameCube pad.
- ``WiiGameCubePad`` - GameCube controller mapping.
- ``WiiPointer`` - IR pointer position (absolute in menus, turn rate in
  gameplay), clamping and resolution scaling.
- ``WiiButtonBindings`` - the binding table.
- ``WiiContainerCursorPolicy`` - cursor behavior inside containers
  (inventory/chest slot navigation).
- ``GuiWiiControls`` - the controls screen.
- ``WiiInputDebug`` - on-screen input diagnostics.

LWJGL shims
-----------

``src/wii/lwjgl`` implements the LWJGL subset for the port:
``Keyboard_wii.cpp`` (key state/events), ``Mouse_wii.cpp`` (pointer events),
``Display_wii.cpp`` (display size, message polling through ``WiiInput::poll``,
close requests from ``WiiSystemEvents``) and ``GLContext_wii.cpp`` (GX
context). ``src/platform/InputBackend_WII.cpp`` produces the
``PlatformTextInputSnapshot``/``PlatformGamepadSnapshot`` values
(``src/platform/Input.h``) from the same state for the Legacy UI and menus.

Supported controllers
---------------------

Wii Remote (with Nunchuk/Classic Controller extensions as reported by
wiiuse), and GameCube pads on the controller ports. The pointer is only used
as a cursor in menus; gameplay uses stick/button input.
