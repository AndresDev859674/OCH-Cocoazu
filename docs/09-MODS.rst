Mods
====

The mod system is a static plug-in interface: mods are C++ classes compiled
into the binary (or loaded from ``.ochpack`` packages that map onto the same
classes), registered in a singleton manager, and dispatched events by it.

IMod
----

``src/mods/IMod.h`` is the interface:

- identity: ``getId``, ``getName``, ``getVersion``, ``getDescription``,
  ``getAuthor``;
- state: ``isEnabled``/``setEnabled`` (meaningful for ordinary mods);
- configuration: ``hasConfigScreen``, ``createConfigScreen(GuiScreen*)``;
- packaging: ``getPackPath``/``setPackPath``; ``isRemovable`` is true only
  when the mod came from a package;
- lifecycle: ``onInit(Minecraft*)``, ``onTick()``;
- hooks: ``onRenderGameOverlay(GuiIngame*, w, h, partialTick)``,
  ``onDrawContainer``, ``onContainerMouseClicked``, ``onContainerKeyTyped``,
  ``onChatMessageReceived``.

ModManager
----------

``ModManager`` (``src/mods/ModManager.h``) is a singleton
(``getInstance()``).

Startup
~~~~~~~

``init(Minecraft*)`` runs once:

1. registers every built-in compiled mod (``reiminimap``, ``herobrine``,
   ``chococraft``, ``toomanyitems``, ``xray``, ``dynamiclights``,
   ``strongholdlocator``, ``villagelocator``, ``serverutils``, ``autologin``,
   ``adminmode``, and ``ps2playlist`` on PS2) if not already present;
2. ``scanAndLoadPacks()`` scans the game ``mods/`` directory for
   ``.ochpack`` archives (``OchPackReader``), creates the matching mod or a
   generic ``DynamicMod``, tags it with the pack path and registers it;
3. ``load()`` reads ``mods.txt``;
4. calls ``onInit`` on every registered mod.

Persistence
~~~~~~~~~~~

``mods.txt`` lives in ``Minecraft::getMinecraftDir()``. Format::

    # OptiCraft Mods Configuration
    reiminimap:false
    toomanyitems:true

``save()`` writes the enabled flag of every registered mod; ``load()`` parses
``id:true|false`` (also accepts ``1``/``ON``) and applies it by id.

Event dispatch
~~~~~~~~~~~~~~

``onTick``, ``onRenderGameOverlay``, ``onDrawContainer``,
``onContainerMouseClicked``, ``onContainerKeyTyped`` and
``onChatMessageReceived`` forward to enabled mods only (the container and
chat hooks return whether a mod consumed the event). ``Minecraft::runTick``
calls ``onTick`` once per tick.

Catalog and registry
~~~~~~~~~~~~~~~~~~~~

- ``getCatalogEntries()`` returns ``CompiledModInfo`` for every registered
  mod plus optional entries from ``mods/catalog.txt``
  (``id|name|version|author|description``). It is the data behind ``GuiMods``.
- ``getCompiledMods()`` lists the mods compiled into the binary (the
  ``compiledModIds`` table) with ``added``/``removable`` flags;
  ``addCompiledMod(id)`` re-registers one (constructing it, calling
  ``onInit`` and saving) and ``removeCompiledMod(id)`` unregisters it. The
  ``GuiCompiledMods`` screen drives this. ``herobrine``, ``chococraft`` and
  ``adminmode`` are marked managed (not removable) because they publish
  global singleton pointers from their constructors.

Packages
~~~~~~~~

``.ochpack`` is an archive with ``mod.info`` metadata. ``installModPack``
validates it, copies it into the game ``mods/`` directory and refreshes the
list; ``deleteMod(id)`` removes an installed pack; ``getInstalledModVersion``
queries it.

Content ownership
~~~~~~~~~~~~~~~~~

Mods that add blocks, items or entities own their ids. The static tables
``getOwnerModForBlock/Item/EntityId/Entity`` and the gates
``isBlockAllowed``/``isItemAllowed``/``isEntityIdAllowed``/``isEntityAllowed``/
``isRecipeAllowed`` make content from a disabled mod inert instead of
corrupting the world. ``getEnabledModsSignature()`` ("id@version;...") and
``gameVersion()`` are stored in ``level.dat``; ``isWorldContentMod`` marks the
mods whose content changes a world (``chococraft``, ``herobrine``).

Screens
-------

- ``GuiMods`` (``src/mods/GuiMods.*``) - the mod catalog: list, search,
  filter tabs, enable/disable, config, texture packs, ``Load .och``.
- ``GuiCompiledMods`` - the registry of compiled mods (add/remove).
- ``GuiLoadModsMenu`` - source selection (file/device/USB) reached from the
  catalog; ``GuiLoadModsList`` browses and installs; ``GuiConfirmModInstall``
  asks for confirmation and returns to the catalog.

Built-in mods
-------------

``src/mods`` contains ``adminmode``, ``autologin``, ``chococraft``,
``dynamiclights``, ``herobrine``, ``ps2playlist`` (PS2), ``reiminimap``,
``serverutils``, ``strongholdlocator``, ``toomanyitems``, ``villagelocator``
and ``xray``. Each is an ``IMod`` implementation with optional world content,
HUD, container or config screen hooks.
