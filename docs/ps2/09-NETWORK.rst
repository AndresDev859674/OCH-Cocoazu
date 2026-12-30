Network
=======

Networking is optional (``ps2_enable_network``). When enabled, the port uses
ps2ip over the SMAP Ethernet driver and the normal client networking stack
(``08-NETWORKING.rst`` in the main series); when disabled, multiplayer and the
network-dependent log mirror are compiled out.

Stack
-----

``Ps2Network`` (``src/ps2/network/Ps2Network.cpp``):

- ``initialize()`` - idempotent, guarded by a mutex and atomics. It brings up
  the ps2ip stack (DHCP by default, or the static address/mask/gateway/DNS
  from the Meson options ``ps2_static_ip``, ``ps2_static_mask``,
  ``ps2_static_gateway``, ``ps2_static_dns``), waits for the SMAP interface
  and records the local IPv4 address in network byte order.
- ``isReady()`` - stack state for the game.
- ``localAddressNetworkOrder()`` - the bound address, used when creating
  sockets.

Under ``PS2_REMOTE_DEBUG`` the build links ps2link's ``ps2ips`` instead and
reads the existing ``sm0`` configuration through
``ps2ipc_ps2ip_getconfig`` (a libps2ips-internal RPC) so client sockets bind to
the ps2link-owned interface instead of reconfiguring it. The sm0 address,
mask, gateway and DHCP status are logged for every attempt.

The IOP tcpip thread runs at priority 88, application network workers at 92
and main at 96 (``Ps2ThreadPriority``) so the stack can always run while the
frame loop is busy-waiting on vsync.

Java shim and TLS
-----------------

- ``src/ps2/JavaNetwork_ps2.cpp`` implements the ``JavaNetwork`` socket
  abstraction on top of ps2ip.
- ``src/ps2/network/Ps2TlsEntropy.cpp`` feeds the TLS entropy source used by
  the console HTTP/TLS layer (``src/platform/net/ConsoleTls``,
  ``ConsoleHttp``) for account services.
- ``src/java/JavaNetwork.cpp`` is excluded on PS2 by the source selection.

Multiplayer
-----------

The PS2 port joins Minecraft 1.2.5-era servers and uses the multi-version
client stack. Because of the 32 MB budget, the view distance is capped at 3
chunks and the deferred-chunk cache is tightly bounded
(``05-WORLD-AND-STREAMING.rst``).

Log mirroring
-------------

With ``PS2_NETLOG_HOST`` set at build time, every ``debug.log`` line is also
sent as a UDP datagram to that host on port 9999 (requires networking). The
same mechanism is used for remote debugging alongside ``Ps2RemoteDebug``.
