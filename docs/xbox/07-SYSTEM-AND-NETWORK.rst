System and network
==================

``src/xbox/system`` holds the console services that are not rendering,
storage or input: bootstrap, clock, networking, TLS, logging and the
watchdog.

Bootstrap
---------

``XboxBootstrap::initialize()`` logs the entry and calls
``lwjgl::Display::create()``, which brings up the D3D device, the input poll and
the video mode. ``shutdown()`` is the exit hook. It runs after
``XboxGameDrive::mapToImageFolder`` and the writable-root selection in
``main()`` (``05-STORAGE.rst``).

Networking
----------

``XboxNetwork`` (``XboxNetwork.h``/``.cpp``) is the shared XNet layer for
everything that talks to the network:

- ``initialize()`` calls ``XNetStartup`` with the security check bypassed
  (the only mode that can reach PCs and ordinary servers), then
  ``WSAStartup``, and waits for the dashboard/DHCP address. It is idempotent
  and thread-safe.
- ``resolveIPv4(host, address)`` accepts dotted IPv4 or a DNS name resolved
  with ``XNetDnsLookup``; ``resolveIPv4Timeout`` bounds it.
  ``resolveMinecraftSrv`` queries ``_minecraft._tcp.<host>`` through a public
  resolver.
- TCP is exposed as blocking-style helpers over a non-blocking socket, so one
  thread may send while another waits in ``tcpRecv``:
  ``tcpConnect``/``tcpConnectTimeout``, ``tcpRecv``/``tcpRecvTimeout``,
  ``tcpSend``/``tcpSendTimeout``, ``tcpShutdown``, ``tcpClose``.
  ``setThreadConnectCancel`` lets the "Connecting" screen abort a connect
  (checked every 250 ms; one slot).
- UDP helpers (``udpConnect``, ``udpSend``, ``udpRecvTimeout``, ``udpClose``)
  serve RakNet/Bedrock through the protocol layer.
- ``hasLink()``, ``tickMs()`` and ``lastError()`` expose the stack state.

``JavaNetworkXbox.cpp`` (``src/java``) is the socket stream used by the game's
networking code. The Xbox has no console HTTP/TLS service of its own beyond
the TLS session below.

TLS
---

``XboxTls`` (``XboxTls.h``) is a TLS 1.2 client over an already connected
socket, using the same mbedTLS library and configuration as the Classic Xbox
Store:

- "relaxed" HTTPS: the connection is encrypted and sends SNI, but the server
  certificate chain is **not** verified (a root store would cost hundreds of
  KB of RAM). It is fine for texture pack and skin downloads, never for
  passwords.
- Blocking calls (``open``, ``send``, ``recv``, ``close``) must run on a worker
  thread, never the render thread.
- ``shutdown()`` frees the shared TLS state (random generator, entropy,
  configuration) when leaving a download screen; ``open`` prepares it again.

mbedTLS is configured by ``src/xbox/system/mbedtls_config.h`` (console
configuration).

Logging
-------

- ``XboxNetLog`` sends the log over UDP to ``xbox_netlog_host`` when the build
  defines it.
- ``XboxLogRing`` keeps the last 64 KB in guest memory (``02-RUNTIME-AND-CRT``).
- ``XboxNetCodeSection`` is the Xbox counterpart of the network-section
  reference tracking used to order shutdown.
- On-disk ``debug.log`` is off by default (``XBOX_DISK_LOG``).

Watchdog and clock
------------------

``XboxWatchdog`` (log builds only) publishes the main loop's phase and
subphase; ``xboxGetMonotonicMicros`` is the monotonic clock. Both are described
in ``02-RUNTIME-AND-CRT.rst``.

Video
-----

``XboxVideoMode`` (480p/720p, pillarbox) is described in ``03-RENDERER.rst``.
