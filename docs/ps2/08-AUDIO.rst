Audio
=====

The PS2 backend is audsrv on the SPU2, driven by ``SoundManager_PS2.cpp``
(``src/platform/audio``) with the streaming decoder in ``src/ps2/audio``.
``ps2_enable_sound`` builds it; without sound the facade is the ``NO_SOUND``
stub.

Modules
-------

The audsrv IOP module is loaded from the data tree by
``Ps2IrxLoader::load("irx/audsrv.irx", fallbackPath)``, falling back to the
SDK path. The sound manager also needs the SPU2 initialization that audsrv
performs at startup.

ADPCM voices
------------

- The SPU2 voice pool starts at voice 2 with 24 usable voices
  (``PS2_ADPCM_FIRST_VOICE = 2``, ``PS2_ADPCM_VOICE_COUNT = 24``); voices 0-1
  are reserved by audsrv.
- Each effect is a cached ``audsrv_adpcm_t`` sample; allocation is round-robin
  over the voices, skipping ones still playing.
- Volume is expressed in SPU2 units (0..``MAX_VOLUME``), not the game's 0..1
  float.
- Cached ADPCM data is capped at 1 MB (``PS2_MAX_CACHED_ADPCM_BYTES``); larger
  assets are rejected unless the caller allows them.
- Assets must have a 16-byte header followed by 16-byte blocks
  (``PS2_ADPCM_HEADER_BYTES``/``PS2_ADPCM_BLOCK_BYTES``).
- The last two ADPCM blocks are rewritten as a silent, self-looping tail so
  the SPU2 does not loop the last real block's audio.

Music streaming
---------------

``Ps2MusicStream`` (``.h``/``.cpp``) plays a streamed track on its own thread
(``Ps2ThreadPriority::kMusicStream``):

- ``start(path, volume)``, ``stop()``, ``active()``, ``setVolume(volume)``.
- ``Ps2AdpcmStreamDecoder`` parses the stream header (16 bytes: version,
  channels, loop flag, sample rate, samples per channel) and decodes 16-byte
  blocks to 28 PCM samples per channel, carrying the two history samples per
  channel between blocks.
- ``Ps2StreamFile`` reads the file incrementally so the whole track is never
  resident.

Sound effects, music and streaming all enter through the shared
``SoundManager`` facade (``net/minecraft/src/SoundManager``); the PS2
implementation decides when to use a voice, the ADPCM cache or the stream
thread. ``AudioAssetFormat``/``AudioSpatialization`` (``src/platform/audio``)
describe the supported asset formats and the stereo/positional mapping.

The music thread is starved if main never yields - the reason main runs at
priority 96 (``02-SYSTEM-AND-MEMORY.rst``).
