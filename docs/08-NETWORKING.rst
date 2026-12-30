Networking
==========

The client speaks several Minecraft wire protocols. The transport, the
1.2.5-era packet layer and the protocol translators are separate pieces.

Transport
---------

``NetworkManager`` (``src/net/minecraft/src/network/NetworkManager``) owns the TCP
socket and the reader/writer threads. Its constructor receives host, port,
username, a ``NetHandler`` and the protocol version. ``addToSendQueue``
enqueues packets; the write thread serializes them; the read thread feeds
``processReadPackets``, which dispatches handlers on the game thread.
Counters used by the F3 overlay: read-queue packets/bytes, socket bytes
received/sent, active read/write threads, received entity packets.

Sockets come from ``java/JavaNetwork`` (``JavaNetworkStream.h``), with
platform implementations ``JavaNetwork_ps2.cpp``, ``JavaNetwork_wii.cpp``
and a Win32/Xbox path. On consoles the underlying stacks are PS2SDK
ps2ip/SMAP, libogc's network stack and Xbox XNet respectively. HTTP/TLS for
account services on consoles goes through ``src/platform/net``
(``ConsoleHttp``, ``ConsoleTls``, ``ConsoleAuthCaBundle.h``).

Packet layer
------------

``Packet`` and its subclasses (``Packet0KeepAlive`` ... ``Packet255``...) are
the 1.2.5 packet model. ``NetClientHandler`` implements ``NetHandler``: it
dispatches each received packet into the world (time/weather, chunk data,
entities, windows, chat, stats, disconnect) and provides the send helpers the
game uses. ``Minecraft::getSendQueue()`` exposes it.

Protocol adapters
-----------------

``src/net/minecraft/src/protocol`` (36 files) is a multi-version layer built
around ``IProtocolAdapter`` (``ProtocolAdapter.h``) and
``ProtocolRegistry``/``ProtocolAdapterFactory``.

Registry constants (``ProtocolRegistry.h``): ``kAutoProtocol = 0``,
``kProtocol1710 = 5``, ``kProtocol189 = 47``, ``kNative152Protocol = 61``,
``kNative164Protocol``, ``kBedrockAutoProtocol = 100000``,
``kDefaultProtocol = kProtocol1710``. ``kNative*`` values are handled by the
native packet layer; the rest go through an adapter.

``createProtocolAdapter(id, host, port)`` selects:

- ``Translator189Adapter`` for 1.8.9 (``kProtocol189``),
- ``BedrockAdapter`` for Bedrock (RakNet; ``BedrockCrypto``, ``RakNetClient``,
  ``SnappyCodec``, ``DnsSrv``),
- ``ModernJavaAdapter`` for modern Java versions (Netty pipeline,
  ``JavaNettyPipeline``, ``ModernEntityTables``, ``ModernItems164``,
  ``NbtWire``, ``HorseWire``, ``WireCodec``),
- ``java17::Connection17`` for 1.7.10 when ``OPTICRAFT_NATIVE17`` is on
  (default): the 1.7.10 protocol is read and written directly
  (``Packets17``, ``PlayIn17``, ``PlayOut17``, ``Data17``),
- ``PreFlatteningAdapter`` for Netty pre-flattening versions (1.8-1.12;
  ``PreFlatteningMappings``),
- ``PreNettyLegacyAdapter`` for pre-Netty versions,
- ``Legacy29Bridge`` for very old handshakes.

With ``-Dopticraft_native17=false`` 1.7.10 falls back to the adapter. 1.7.2
always uses an adapter.

Server list ping
~~~~~~~~~~~~~~~~

``ProtocolAdapterFactory`` also parses the status response. It accepts the
modern JSON form, the legacy ``motd§online§max`` form (b1.8-1.3) and the
older ``motd§online§max`` variant, and resolves the protocol id when the
server entry did not specify one. ``GuiMultiplayer``/``ThreadPollServers``
use it to display MOTD, player counts, version and ping.

Encryption
----------

Online-mode sessions need RSA/AES key exchange. ``EncryptionAdapter_189``
and ``EncryptionAdapter_340`` wrap the crypto for the native and translated
paths (mbedtls on consoles, the vendored mbedtls on all targets). Native
protocol 61 installs AES-128-CFB8 before ``Packet252SharedKey`` is queued
(``NetworkManager::setNativeEncryption``).

UI
--

``GuiMultiplayer`` (server list, add/edit servers stored in
``servers.dat`` through ``ServerNBTStorage``), ``GuiServerInfo``,
``GuiConnecting`` (connect + download terrain) and ``GuiDisconnected``
(error/retry). Server entries can carry an explicit protocol id; otherwise
the list ping resolves it.

Shutdown
--------

The network section holds references that must be released before the
process exits: ``NetCodeSection`` tracks them and ``Minecraft`` consults it
during shutdown (``NetCodeSection::holdForExit``). ``NetworkManager``'s
destructor stops both threads and closes the socket; ``closeConnection`` and
``networkShutdown`` are the in-game paths.
