Network and audio
=================

Network
-------

Networking is optional (``wii_enable_network``, default on; without it the
build defines ``NO_NETWORK``). ``WiiNetwork`` (``src/wii/WiiNetwork.h``/
``.cpp``) wraps libogc's network stack:

- ``initialize()`` starts networking with the connection configured in the
  Wii System Menu; it is safe to call repeatedly and failed attempts may be
  retried.
- ``isReady()``, ``localAddress()`` and ``shutdown()`` expose the state.

``src/wii/JavaNetwork_wii.cpp`` implements the ``JavaNetwork`` socket
abstraction on top of the stack. The generic client networking layer
(``NetworkManager``, protocol adapters) is described in the main series'
``08-NETWORKING.rst``; on Wii the console HTTP/TLS services
(``src/platform/net``) serve account services and mbedTLS comes from the
vendored tree with the console configuration.

Audio
-----

``wii_enable_sound`` builds the ASND backend (``SoundManager_WII.cpp`` in
``src/platform/audio``, linked with ``-lasnd``); otherwise the ``NO_SOUND``
stub is used.

- Voice 0 is reserved for music/streaming. One-shot sound effects use voices
  1..MAX_SND_VOICES-1 with a decoded-PCM cache; the cache is bounded, and an
  entry can be evicted while its voice still reads it, which is why eviction
  is checked with ``ASND_TestPointer``.
- If all SFX voices are busy, the oldest one is stopped and reused.
- ASND/DSP reads through DMA, not the CPU cache, so buffers are padded and
  flushed before being handed to a voice.
- Music and jukebox streaming share voice 0: Ogg Vorbis is decoded with
  stb_vorbis and fed through a double buffer with an ASND voice callback
  (``wiiStreamCallback``); tracks of several MB are never fully resident.

``GameSettings`` audio options map onto the ``SoundManager`` facade; the
level files are read from ``data/resources``.

Video and audio assets are described in the main series (``GAME_DATA.md`` and
``07-RENDERING.rst``).
