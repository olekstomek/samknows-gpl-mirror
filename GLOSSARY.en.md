# Glossary

**Wersja polska:** [GLOSSARY.md](GLOSSARY.md) · [GPL code analysis](ANALYSIS.en.md) · [UKE probe test](SMJI.en.md)

Short explanations of the abbreviations and terms used in [ANALYSIS.en.md](ANALYSIS.en.md) and [SMJI.en.md](SMJI.en.md),
grouped by topic. Many entries come with an analogy (often from backend development or everyday life) and a link to the place
where the term matters for this repository. In both documents the first occurrence of a term links here.

> The definitions are deliberately simplified, so the analysis can be read without opening the specifications.
> Corrections and new entries: [issues](https://github.com/olekstomek/samknows-gpl-mirror/issues) or a pull request.

## Contents

1. [Local network and Ethernet](#1-local-network-and-ethernet)
2. [Addresses, routing and network services](#2-addresses-routing-and-network-services)
3. [Transport and line quality](#3-transport-and-line-quality)
4. [Wi-Fi](#4-wi-fi)
5. [Fibre access and the telecoms market](#5-fibre-access-and-the-telecoms-market)
6. [Security and cryptography](#6-security-and-cryptography)
7. [Hardware](#7-hardware)
8. [Firmware, OpenWrt and booting](#8-firmware-openwrt-and-booting)
9. [Measurements and the SamKnows system](#9-measurements-and-the-samknows-system)
10. [Voice and video](#10-voice-and-video)
11. [Licences](#11-licences)
12. [Polish institutions, law and procedures](#12-polish-institutions-law-and-procedures)

---

## 1. Local network and Ethernet

- <a id="lan"></a>**LAN** (Local Area Network): the local network, meaning the devices at home or in the office. The probe's
  LAN1–LAN4 ports connect the home network behind the probe. Where: [SMJI 4][S4].
- <a id="wan"></a>**WAN** (Wide Area Network): the side facing the internet. The probe's WAN port goes to the operator's router,
  and the UKE terms of service count foreign traffic on exactly this interface. Where: [SMJI 6, protection][S6-protection].
- <a id="gbe"></a>**GbE, 1000Base-T, 2.5 GbE** (Gigabit Ethernet): Ethernet over twisted pair at 1 Gb/s (1000Base-T)
  or 2.5 Gb/s. 10Base-T is the old 10 Mb/s standard. A 1 GbE port carries at most about 941 Mb/s of TCP data,
  because headers and gaps between frames take part of the bandwidth. Where: [SMJI 8][S8].
- <a id="ramka"></a>**Ethernet frame**: the unit of data in Ethernet. A 1500-byte IP packet (the MTU) takes 1538 bytes on the wire
  with the preamble, header, checksum and inter-frame gap. *Analogy:* a car on a motorway takes more space than its own length,
  because it needs a gap to the next one. Where: [SMJI 8][S8].
- <a id="mac"></a>**MAC address**: the hardware address of a network card (for example `24:0B:88:…`). The first three bytes
  (the prefix, or OUI) identify the manufacturer, which is how the probe's factory was found. A MAC address uniquely identifies
  a device, so it is blurred in the photos. Where: [SMJI 3][S3], [SMJI 12][S12].
- <a id="switch"></a>**Switch**: a device that forwards frames between ports by MAC address, in hardware, without the CPU.
  In the WB8 it is built into the MT7621 chip (MT7530). *Analogy:* a parcel sorting hub that reads only the recipient code,
  never the contents. Where: [ANALYSIS 5][A5], [SMJI 4][S4].
- <a id="bridge"></a>**Bridge (`br-lan`, `br-wan`)**: a software switch in the Linux kernel that joins several interfaces into one
  network. Unlike a hardware switch, all traffic goes through the CPU, so plain interface counters are enough. Where: [ANALYSIS 5][A5].
- <a id="vlan"></a>**VLAN** (Virtual LAN): splitting one physical switch into several logical networks. Routers usually use it to
  separate the WAN port from the LAN ports. The WB8 turns VLANs off, so all ports are in one network. *Analogy:* one office
  building with separate access cards for each floor. Where: [ANALYSIS 5][A5], [SMJI 4][S4].
- <a id="mib"></a>**MIB counters**: traffic counters (bytes, frames, errors) kept by the switch for each port, for example
  `IfInOctets` and `IfOutOctets`. The name comes from SNMP (Management Information Base). The probe reads them to know how much
  traffic the household generates. *Analogy:* Prometheus counters that only go up. Where: [ANALYSIS 5][A5].
- <a id="arl"></a>**ARL** (Address Resolution Logic): the switch table that remembers which port each MAC address is behind.
  SamKnows added code to OpenWrt to read it on the MT7530. *Analogy:* a seating chart of who sits at which desk. Where: [ANALYSIS 5][A5].
- <a id="swconfig"></a>**swconfig**: the OpenWrt tool for configuring hardware switches (ports, VLANs, counters). Newer OpenWrt
  replaces it with DSA, where switch ports are ordinary Linux interfaces. Where: [ANALYSIS 5][A5].
- <a id="phy"></a>**PHY, RGMII, SGMII**: a PHY is the chip that turns the signal on the cable into digital data. RGMII and SGMII are
  interfaces between a PHY or switch and the CPU. In the WB9+ the LAN switch connects to the CPU over 1 Gb/s RGMII,
  which limits the total household traffic. Where: [ANALYSIS 5][A5].
- <a id="promisc"></a>**Promiscuous mode**: the network card receives every frame, not only those addressed to it. Packet capture
  tools (libpcap, tcpdump) use it. Where: [ANALYSIS 5][A5].
- <a id="gro"></a>**GRO** (Generic Receive Offload): the kernel merges many received packets into one large one to save CPU.
  The WB8 turns it off because it distorts measurements of timing and packet counts. *Analogy:* batching queries, which speeds up
  processing but spoils the latency measurement of a single query. Where: [ANALYSIS 11][A11].
- <a id="rj45"></a>**RJ-45**: the connector on an Ethernet (twisted pair) cable. Where: [SMJI 10][S10].

## 2. Addresses, routing and network services

- <a id="ip"></a>**IP, IPv4, IPv6**: the addressing protocol of the internet. IPv4 addresses are 32-bit (for example `192.168.1.10`),
  IPv6 addresses 128-bit. An automatically generated IPv6 address (SLAAC with EUI-64) can contain the MAC address, so it is hidden
  in the materials. Where: [SMJI 12][S12].
- <a id="publiczny-ip"></a>**Public IP address**: the address under which the line is visible on the internet. It lets the operator
  link a UKE report to a specific service, so it is covered in the report screenshots. Where: [SMJI 5, report][S5-report].
- <a id="dhcp"></a>**DHCP, DHCPv6**: the protocol a device uses to get an IP address, gateway and DNS from a server (usually the router).
  The probe is a DHCP client of the operator's router (`udhcpc`, `odhcp6c`) and has no DHCP server of its own. *Analogy:* a hotel
  reception that assigns a room number for the length of the stay. Where: [SMJI 4][S4], [SMJI 10][S10].
- <a id="nat"></a>**NAT** (Network Address Translation): the router swaps the private addresses of home devices for one public
  address and back. The probe does **no** NAT; it switches frames like an ordinary switch. *Analogy:* an office phone exchange:
  one number outside, extensions inside, and the exchange remembers who is calling whom. Where: [SMJI 4][S4], [ANALYSIS 1][A1].
- <a id="routing"></a>**Routing and forwarding**: passing packets between different networks (for example from the LAN to the internet).
  This is the core job of a router. The probe does not route (`ip_forward` is off); it is just a host on the network.
  Where: [ANALYSIS 8][A8].
- <a id="routing-zrodlowy"></a>**Source-based (policy) routing**: choosing a route by the packet's source address
  (`ip rule add from <ip> table …`). In the WB8 it lets a test run specifically over 2.4 GHz Wi-Fi, 5 GHz or the cable.
  Where: [ANALYSIS 5][A5].
- <a id="brama"></a>**Gateway**: the router through which a device sends traffic outside its local network. Where: [SMJI 4][S4].
- <a id="firewall"></a>**Firewall, netfilter, conntrack**: netfilter is the packet filtering framework in the Linux kernel, and conntrack
  tracks connection state (needed for NAT, among other things). The probe does not need them, and conntrack would cost CPU and add
  latency, so SamKnows turns it off. Where: [ANALYSIS 8][A8].
- <a id="dns"></a>**DNS** (Domain Name System): turns names (for example `dcs.samknows.com`) into IP addresses. *Analogy:* the
  internet's phone book. One of the SamKnows tests measures DNS response time. Where: [SMJI 11][S11].
- <a id="mdns"></a>**mDNS** (multicast DNS): discovering devices on the local network without a DNS server (printers, Chromecasts).
  The WB8 v5 has `umdns`, probably so that an app can find the probe. Where: [ANALYSIS 6][A6].
- <a id="upnp"></a>**UPnP, IGD** (Universal Plug and Play, Internet Gateway Device): a protocol that lets devices on the home network
  talk to the router without configuration, for example to ask for a port to be opened or to read the external address and line
  counters (the IGD profile). The probe firmware includes `libminiupnpc`, but the experiment suggests that the agent does not use
  UPnP to detect traffic. *Analogy:* a building reception that any tenant can ask to open a door without asking the manager.
  Where: [ANALYSIS 6][A6], [SMJI 6, protection][S6-protection].
- <a id="http"></a>**HTTP, HTTPS**: the protocol of web pages and most APIs. HTTPS is HTTP inside [TLS](#tls). The probe gets the time
  over plain HTTP and uses HTTPS for the rest of its communication with the DCS. Where: [ANALYSIS 3][A3].
- <a id="ntp"></a>**NTP** (Network Time Protocol): the clock synchronisation protocol. Despite the name `ntp.samknows.com`,
  SamKnows gets the time with a plain HTTP request. Where: [ANALYSIS 3][A3].
- <a id="utc"></a>**UTC** (Coordinated Universal Time): time with no time zone and no daylight saving. The SMJI panel and report
  give times in UTC without saying so. Poland is UTC+1 in winter and UTC+2 in summer. Where: [SMJI 5][S5].
- <a id="cdn"></a>**CDN** (Content Delivery Network): servers spread close to users that serve popular content (video, updates).
  *Analogy:* the local warehouses of a large online shop. Where: [SMJI 11][S11].
- <a id="ixp"></a>**Internet exchange point (IXP: EPIX, Thinx, TPIX, Equinix)**: a place where many operators' networks connect
  directly. EPIX, Thinx and TPIX operate in Poland, and Equinix is an international data centre company with exchange points.
  According to the OPZ, the SMJI test servers sit there. *Analogy:* an interchange station where carriers swap passengers.
  Where: [SMJI 6, QoS][S6-qos].
- <a id="lte"></a>**Cellular modem (QMI, MBIM, NCM, 3G/4G)**: QMI and MBIM are control interfaces for USB modems, and NCM is a way
  of carrying Ethernet frames over USB. Their drivers in the WB8 image suggest that the probe can also measure mobile internet.
  Where: [ANALYSIS 6][A6].

## 3. Transport and line quality

- <a id="tcp"></a>**TCP** (Transmission Control Protocol): a protocol with acknowledgements that guarantees in-order delivery.
  Web pages, file downloads and speed tests use it. *Analogy:* registered mail with a delivery receipt. Where: [SMJI 6, QoS][S6-qos].
- <a id="udp"></a>**UDP** (User Datagram Protocol): a protocol without acknowledgements or retransmission. Faster, but packets can be
  lost. Voice (RTP), DNS and games use it. *Analogy:* a postcard. Where: [ANALYSIS 6][A6].
- <a id="ack"></a>**ACK**: a TCP acknowledgement of received data. When the upload direction is full, acknowledgements wait in the
  queue and downloads slow down too. Where: [SMJI 6, QoS][S6-qos].
- <a id="okno-tcp"></a>**TCP window and congestion control**: TCP gradually increases how much data it sends without waiting for an
  acknowledgement and cuts back after a lost packet. The line is shared roughly equally between connections, not between devices,
  so a program with many connections gets a bigger share. *Analogy:* a database connection pool: a service that holds 8 of 9
  connections gets 8/9 of the throughput. Where: [SMJI 6, QoS][S6-qos].
- <a id="rtt"></a>**RTT** (Round-Trip Time): the time for a packet to reach its destination and for the reply to come back. It is the
  number `ping` shows. A connection with a shorter RTT ramps up faster and wins in the router's queue. Where: [SMJI 6, QoS][S6-qos].
- <a id="ping"></a>**Ping, latency**: measuring RTT with ICMP packets. Latency under load (for example `dlping`) measures ping during a
  full download and shows whether the router has oversized buffers (bufferbloat). Where: [SMJI 11][S11].
- <a id="jitter"></a>**Jitter and packet loss**: jitter is the variation in delay between consecutive packets, and loss is packets
  that never arrive. For voice calls they matter more than raw speed. *Analogy:* a bus that is on time on average but arrives
  5 minutes early one day and 5 minutes late the next. Where: [ANALYSIS 6][A6].
- <a id="przepustowosc"></a>**Throughput, Mb/s**: data per second. 1 Mb/s is a million bits per second, or 0.125 MB/s.
  Operators quote speeds in Mb/s, while download managers usually show MB/s. Where: [SMJI 5][S5].
- <a id="shaper"></a>**Rate limiter (shaper, policer)**: the operator's mechanism that caps the line at the contracted speed. It is
  usually set a little higher (here by 3.8% and 6.2%) so that after protocol overhead the customer sees the full figure.
  Where: [SMJI 5][S5].
- <a id="qos"></a>**QoS** (Quality of Service): giving priority to selected traffic, for example voice over file downloads.
  In theory an operator could use it to favour the test servers. *Analogy:* a bus lane. Where: [SMJI 6, QoS][S6-qos].
- <a id="dscp"></a>**DSCP, CS6**: a field in the IP header that marks the traffic class for QoS. CS6 is the class usually used for
  network control traffic, and the SamKnows SIP client uses it for voice by default. Where: [ANALYSIS 6][A6].
- <a id="cross-traffic"></a>**Cross-traffic**: household traffic during a measurement. It lowers the result, so the probe detects it
  and postpones the test above 200 kb/s. It only sees traffic that passes through it, though. *Analogy:* a rate limiter that counts
  requests on only one instance behind a load balancer. Where: [ANALYSIS 5][A5], [SMJI 6, protection][S6-protection].
- <a id="thundering-herd"></a>**Thundering herd**: thousands of devices that start at the same moment after a power cut and query the
  server in the same second. A random 0–59 s delay spreads the requests out. *Analogy:* retry with jitter in an HTTP client.
  Where: [ANALYSIS 3][A3].

## 4. Wi-Fi

- <a id="ssid"></a>**SSID**: the name of a Wi-Fi network. Where: [SMJI 6, protection][S6-protection].
- <a id="beacon"></a>**Beacon**: a frame an access point sends several times a second to announce its network. A hidden network also
  sends beacons, just with an empty SSID. The probe does not show up in a Wi-Fi analyser because it transmits nothing.
  Where: [SMJI 6, protection][S6-protection].
- <a id="tryby-wifi"></a>**Radio modes: AP, sta, monitor**: an AP (access point) broadcasts a network, sta (station) is a client that
  joins someone else's network, and monitor only listens passively to everything on the air. The WB8 v5 radios are in monitor
  mode by default. *Analogy:* the AP is a radio station, sta is a listener tuned to one station, and monitor is a scanner that
  listens to every frequency. Where: [ANALYSIS 5][A5], [SMJI 6, protection][S6-protection].
- <a id="wps"></a>**WPS** (Wi-Fi Protected Setup): pairing with a Wi-Fi network by pressing a button instead of typing a password.
  On the WB8 the WPS button turns the radio into a client of the home router. Where: [ANALYSIS 5][A5].
- <a id="pasma"></a>**2.4 GHz and 5 GHz**: the two Wi-Fi bands. 2.4 GHz has more range, 5 GHz more speed and less interference.
  Wi-Fi 6 (802.11ax) is the newer standard found in the WB9+. Where: [ANALYSIS 2][A2].
- <a id="mac80211"></a>**mac80211, mt76, wpa_supplicant, hostapd**: mac80211 is the shared Wi-Fi layer in the Linux kernel, mt76 is the
  open driver for MediaTek chips, wpa_supplicant runs a Wi-Fi client and hostapd an access point. Where: [ANALYSIS 8][A8].

## 5. Fibre access and the telecoms market

- <a id="ftth"></a>**FTTH** (Fibre To The Home): optical fibre run all the way into the flat or house. Where: [SMJI 4][S4].
- <a id="olt-ont"></a>**OLT, ONT**: in a PON fibre network the OLT (Optical Line Terminal) sits at the operator and serves many customers
  over one fibre divided by a splitter, and the ONT (Optical Network Terminal) is the "fibre modem" at the customer's premises.
  *Analogy:* the OLT is a server and the ONT a client, one to many. Where: [SMJI 4][S4].
- <a id="pon"></a>**PON, GPON, XGS-PON**: a passive optical network, where one fibre from the OLT is split passively between many
  customers. GPON gives 2.5 Gb/s down and 1.25 Gb/s up for the whole tree, XGS-PON a symmetric 10 Gb/s. Operators sell 2 Gb/s and
  faster lines on XGS-PON, which SMJI cannot measure. Where: [SMJI 8][S8].
- <a id="hurt"></a>**Wholesale access, infrastructure operator**: the infrastructure operator (here Fiberhost) builds the network, and
  the retail operator (here T-Mobile) sells a service on it under its own brand. *Analogy:* an online shop that rents warehouses
  and couriers from a logistics company. Where: [SMJI 4][S4].
- <a id="margin-squeeze"></a>**Margin squeeze test**: a check whether the wholesale price leaves competitors room for profit at the
  retail price. UKE applies it to POPC networks. Where: [SMJI 4][S4].
- <a id="popc"></a>**POPC** (Digital Poland Operational Programme 2014–2020): the EU programme that funded both the Fiberhost network
  (priority axis I, broadband networks) and SMJI (axis II, public e-services). Where: [SMJI 4][S4], [SMJI 9][S9].

## 6. Security and cryptography

- <a id="tls"></a>**TLS** (Transport Layer Security): encrypts a connection and checks that the right server is on the other end.
  It is the "S" in HTTPS. Checking a certificate needs a correct date, so a probe without an RTC first gets the time over plain HTTP.
  *Analogy:* a conversation in a closed room after checking the other person's ID. Where: [ANALYSIS 3][A3], [ANALYSIS 9][A9].
- <a id="certyfikat"></a>**Certificate, CA, root CA, CN**: a certificate proves a server's identity and is signed by a certificate
  authority (CA). A root CA is the authority at the top of the chain of trust, which the device trusts up front. The CN (Common Name)
  is the host name in the certificate. When a root CA expires (as AddTrust did in 2020), devices with an old certificate store stop
  connecting. *Analogy:* a notary certifies a document, and the state certifies the notary. Where: [ANALYSIS 9][A9].
- <a id="pinning"></a>**Certificate pinning**: the client accepts only a specific certificate or key, not any one signed by a trusted CA.
  The probe code shows no pinning. Where: [ANALYSIS 9][A9].
- <a id="rsa"></a>**RSA, public and private keys**: asymmetric cryptography. Anyone can encrypt or verify a signature with the public key,
  but only the holder of the private key can decrypt or sign. The 2011 dcsclient generated an RSA key pair for the device.
  *Analogy:* a letterbox: anyone can drop a letter in, but only the owner has the key. Where: [ANALYSIS 3][A3].
- <a id="hash"></a>**Hash, SHA-1, SHA-256, MD5-crypt**: a hash function turns data into a short "fingerprint". This repo uses SHA-256 to
  check that files are identical (`SHA256SUMS`). SHA-1 is too weak for signatures today, and MD5-crypt (`$1$…`) for storing
  passwords, because a single graphics card tries tens of millions of passwords per second. Where: [ANALYSIS 9][A9], [SMJI 11][S11].
- <a id="ssh"></a>**SSH, dropbear, authorized_keys**: SSH is an encrypted remote terminal, dropbear is its lightweight implementation in
  OpenWrt, and `authorized_keys` lists the public keys that may log in without a password. The probes use port 2222 instead of the
  standard 22. Where: [ANALYSIS 8][A8], [ANALYSIS 9][A9].
- <a id="telnet"></a>**Telnet**: an unencrypted remote terminal, the predecessor of SSH. The password crosses the network in plain text.
  Where: [ANALYSIS 9][A9].
- <a id="failsafe"></a>**Failsafe**: the OpenWrt rescue mode started with a button at boot, giving root access without a password.
  The probes turn it off so that nobody with physical access can get into the system. Where: [ANALYSIS 7][A7], [ANALYSIS 9][A9].
- <a id="konsola"></a>**Serial console (UART)**: pins on the board that let you talk to the bootloader and the system with a USB-UART
  cable. The 2023 firmware disables logins on it. Where: [ANALYSIS 7][A7].
- <a id="exif"></a>**EXIF**: photo metadata (camera, date, often GPS coordinates). It was removed before publishing. Where: [SMJI 12][S12].
- <a id="redakcja"></a>**Covering versus pixelation**: text in the screenshots is covered with a solid box, because pixelation of short
  text (such as numbers) can sometimes be reversed by comparing it with generated variants. Where: [SMJI 12][S12].

## 7. Hardware

- <a id="soc"></a>**SoC** (System on Chip): one chip with the CPU, memory controllers, Ethernet and often a switch. The MT7621 (WB8)
  and MT7622 (WB9+) are MediaTek SoCs. Where: [ANALYSIS 2][A2].
- <a id="mips-arm"></a>**MIPS, ARM, ARM64**: CPU architectures. MIPS (for example the 1004Kc in the WB8) dominated cheap routers and is
  now being replaced by ARM (for example the Cortex-A53 in the WB9+). MIPS16 is a mode with shorter instructions that makes code
  smaller. Where: [ANALYSIS 2][A2], [ANALYSIS 8][A8].
- <a id="ram-flash"></a>**RAM, NOR flash, SPI-NAND**: RAM is working memory, wiped at power-off. Flash stores the firmware: NOR is small
  and reliable (16 MB in the WB8), NAND is larger (128 MB in the WB9+) but needs bad-block handling (hence UBI). The probe keeps tests
  and results in RAM so as not to wear out the flash. Where: [ANALYSIS 3][A3], [ANALYSIS 7][A7].
- <a id="rtc"></a>**RTC** (Real-Time Clock): a battery-backed clock that keeps time while the device is off. Cheap routers do not have
  one, so after boot they think it is 1 January 1970. *Analogy:* a watch that stops when you take it off, so you have to set it
  every time you put it on. Where: [ANALYSIS 3][A3].
- <a id="odm"></a>**ODM** (Original Design Manufacturer): a factory that designs and builds hardware sold under someone else's brand.
  For the Whitebox 8 it is most likely T&W (Shenzhen Gongjin Electronics). Where: [ANALYSIS 11][A11], [SMJI 3][S3].
- <a id="fcc"></a>**FCC ID, IC, HVIN, CE, UL, GS**: hardware certification markings. The FCC ID (USA) and IC (Canada) lead to the
  device's public radio documentation, HVIN is the hardware version number, and CE, UL and GS are safety and conformity marks.
  Where: [SMJI 3][S3].
- <a id="factory"></a>**Factory partition**: the flash area with factory data: MAC addresses and radio calibration. Where: [ANALYSIS 7][A7].
- <a id="dioda"></a>**Status LED**: the probe's only "user interface". The blink rate says what the device is doing. Where: [ANALYSIS 3][A3].

## 8. Firmware, OpenWrt and booting

- <a id="firmware"></a>**Firmware**: the software stored on the device: bootloader, kernel and file system. Where: [ANALYSIS 3][A3].
- <a id="openwrt"></a>**OpenWrt, LEDE**: a Linux distribution for routers and network devices. LEDE was a fork from 2016–2018 that later
  merged back into OpenWrt. Release names include 12.09 Attitude Adjustment, 15.05 Chaos Calmer and 17.01 (LEDE).
  *Analogy:* for SamKnows, OpenWrt is like Spring Boot with a Maven parent: a ready foundation that needs little code of its own.
  Where: [ANALYSIS 4][A4].
- <a id="upstream"></a>**Upstream, fork, diff**: upstream is the original project (here OpenWrt), a fork is a copy developed separately,
  and a diff is the difference between them. The branches in this repo sit on upstream commits, so the diff shows only the SamKnows
  changes. Where: [ANALYSIS 8][A8], [README](README.en.md#history-branches).
- <a id="svn"></a>**SVN, git, trunk, revision**: version control systems. OpenWrt used SVN until 2016, where the main branch is called
  trunk and every change has a revision number (for example r26878). Where: [ANALYSIS 2][A2].
- <a id="buildroot"></a>**Buildroot and toolchain**: the OpenWrt build system (`make world`) first builds the compiler (the toolchain,
  for example GCC), then the kernel, the packages and the finished image. *Analogy:* Maven with a plugin that builds a Docker image
  at the end. Where: [ANALYSIS 4][A4].
- <a id="libc"></a>**uClibc, musl**: lightweight C standard libraries for embedded systems, used instead of the glibc of big distributions.
  Where: [ANALYSIS 4][A4].
- <a id="feed"></a>**Feed (`feeds.conf`)**: an external OpenWrt package repository, pinned to a commit. SamKnows has its own private
  `samknows` feed and a fork of the `packages` feed. *Analogy:* an artefact repository in Nexus. Where: [ANALYSIS 4][A4], [ANALYSIS 8][A8].
- <a id="files"></a>**The `files/` directory**: files copied into the image at the end of the build, overriding the defaults.
  *Analogy:* `src/main/resources`. Where: [ANALYSIS 4][A4].
- <a id="config"></a>**`.config`, diffconfig**: the selection of packages and build options. Where: [ANALYSIS 4][A4].
- <a id="sdk"></a>**OpenWrt SDK**: a bundle with the toolchain and headers for building programs outside the OpenWrt tree. The closed
  SamKnows agent is probably built this way. Where: [ANALYSIS 4][A4], [ANALYSIS 10][A10].
- <a id="opkg"></a>**opkg**: the OpenWrt package manager, the equivalent of `apt`. The probes have no repositories configured.
  Where: [ANALYSIS 4][A4].
- <a id="uci"></a>**UCI, `board.d`**: UCI is the common OpenWrt configuration format (`/etc/config/*`), and the `board.d` scripts generate
  the default configuration on first boot. *Analogy:* an `application.yml` generated for a specific environment. Where: [ANALYSIS 4][A4].
- <a id="procd"></a>**procd, init.d, preinit, inittab**: procd is the OpenWrt init process (PID 1), which starts services from the
  `/etc/init.d` scripts. preinit is the early boot stage (where failsafe lives), and `inittab` defines things like the login console.
  *Analogy:* the bean lifecycle and `@PostConstruct`. Where: [ANALYSIS 4][A4], [ANALYSIS 7][A7].
- <a id="busybox"></a>**BusyBox, cron**: BusyBox is a single program with lightweight versions of the basic Unix tools (`sh`, `ls`, `crond`).
  cron runs jobs at set times. Where: [ANALYSIS 7][A7].
- <a id="kernel"></a>**Kernel, kernel module (kmod)**: the Linux kernel manages hardware and processes. A module (`.ko`, an OpenWrt
  `kmod-*` package) is a driver loaded into the running kernel. Where: [ANALYSIS 10][A10].
- <a id="dts"></a>**DTS** (Device Tree Source): a text description of the board hardware (ports, LEDs, flash partitions) that tells the
  kernel what is on the board. *Analogy:* a configuration file that lets the same code run on different boards.
  Where: [ANALYSIS 4][A4], [ANALYSIS 8][A8].
- <a id="uboot"></a>**U-Boot, bootloader**: the first program after power-on. It sets up memory and loads the kernel from flash.
  `bootdelay` is the time to interrupt the boot with a key (0 closes that door), and `bootcount` counts failed boots.
  *Analogy:* the BIOS or UEFI of a PC. Where: [ANALYSIS 7][A7], [ANALYSIS 8][A8].
- <a id="sysupgrade"></a>**sysupgrade**: the OpenWrt firmware update mechanism. Where: [ANALYSIS 4][A4].
- <a id="ab"></a>**A/B boot, recovery**: two system slots. The new version goes into the inactive slot and boots on trial, and if it
  does not check in, the bootloader goes back to the old one. Recovery is a separate, minimal rescue image. *Analogy:* blue/green
  deployment with automatic rollback after a failed health check. Where: [ANALYSIS 7][A7].
- <a id="ubi"></a>**UBI, FIT, initramfs**: UBI manages NAND flash (volumes, wear, bad blocks), FIT is an image format that bundles the
  kernel and DTS in one file, and initramfs is a file system in RAM loaded with the kernel (for example for recovery).
  Where: [ANALYSIS 7][A7].
- <a id="pstore"></a>**pstore, ramoops**: storing the kernel panic log in a RAM area that survives a reboot. *Analogy:* a flight recorder.
  Where: [ANALYSIS 7][A7].
- <a id="tftp"></a>**TFTP**: a simple file transfer protocol the bootloader can use to fetch an image from the network when recovering
  a device. Where: [ANALYSIS 7][A7].
- <a id="watchdog"></a>**Watchdog**: a mechanism that checks whether a system or service is alive and restarts it when it stops.
  On the probes these are simple scripts (DHCP renewal, weekly reboot). Where: [ANALYSIS 7][A7].

## 9. Measurements and the SamKnows system

- <a id="whitebox"></a>**Whitebox, probe**: the SamKnows measurement device placed at the subscriber's home. UKE calls it a consumer
  probe ("próbnik konsumencki"). WB8, WB8+ and WB9+ are successive models. Where: [ANALYSIS 1][A1], [SMJI 3][S3].
- <a id="agent"></a>**Agent, test package (`testpackage.tar.gz`, `ispmon`)**: the closed test software that the probe downloads from the
  server into RAM at every boot and runs. This way tests change without new firmware. *Analogy:* a JAR fetched at startup from a
  config server. Where: [ANALYSIS 3][A3].
- <a id="dcs"></a>**DCS** (Data Collection Server): the SamKnows server that activates the probe, hands out the test package and
  receives results. `dcsclient` is its client in the firmware. Where: [ANALYSIS 3][A3].
- <a id="harmonogram"></a>**Measurement schedule**: the test plan from the test package. In this test, uploads usually finished at :12
  and downloads at :13. Where: [SMJI 5][S5].
- <a id="zwykle-dostepna"></a>**Normally available speed**: the speed the line reached for 80% of the measurement time. A few low results
  do not move it. *Analogy:* the p20 percentile of response time, only computed for speed. Where: [SMJI 5][S5].
- <a id="pomiar-certyfikowany"></a>**Certified measurement**: a measurement made with a mechanism certified by the President of UKE,
  which can serve as evidence in a complaint. Where: [SMJI 9][S9].
- <a id="iperf"></a>**iperf3, mtr, traceroute**: iperf3 measures TCP and UDP throughput between two computers, and mtr and traceroute
  show the path packets take and the loss at each hop. Where: [ANALYSIS 6][A6], [SMJI 6, plan][S6-plan].
- <a id="webget"></a>**webget, httpgetmt**: SamKnows tests. webget measures how long a page with embedded objects takes to load, and
  httpgetmt downloads data over many parallel HTTP connections (the speed test). Where: [ANALYSIS 6][A6], [SMJI 11][S11].
- <a id="libpcap"></a>**libpcap, tcpdump**: a library and tool for capturing packets. The SamKnows `pcap` program counts only headers,
  not contents. Where: [ANALYSIS 5][A5].
- <a id="lmap"></a>**LMAP** (Large-Scale Measurement of Broadband Performance): an IETF standard (RFC 7594) describing large-scale systems
  of line-measuring probes. Where: [ANALYSIS 11][A11].
- <a id="thousandeyes"></a>**ThousandEyes, Cisco**: since September 2023 SamKnows has belonged to Cisco and operates within Cisco
  ThousandEyes. Where: [SMJI 11][S11].
- <a id="panel"></a>**SMJI panel, probe ID**: the results page for the previous day. The ID on the sticker works like a PIN, so it is
  hidden in the materials. Where: [SMJI 11][S11].

## 10. Voice and video

- <a id="voip"></a>**VoIP, SIP, RTP, SRTP**: VoIP is calls over the internet. SIP sets up and ends the call, RTP carries the audio, and
  SRTP is encrypted RTP. *Analogy:* SIP is arranging the meeting, RTP is the conversation itself. Where: [ANALYSIS 6][A6].
- <a id="ims"></a>**IMS, mediasec**: IMS is the architecture of mobile operators' voice services (VoLTE, Wi-Fi Calling). mediasec
  is a 3GPP extension of the RFC 3329 mechanism (security agreement in SIP) that the phone and the network use to agree on media protection. Where: [ANALYSIS 6][A6].
- <a id="pjsip"></a>**pjsip, pjproject**: an open SIP and media library under the GPL or a commercial licence. The SamKnows SIP client
  and server grew out of its `siprtp.c` sample. Where: [ANALYSIS 8, SIP][A8-sip].
- <a id="hls"></a>**HLS, FLV, demuxer, ffmpeg**: HLS and FLV are video streaming formats, a demuxer splits a stream into video and audio,
  and ffmpeg is a video processing library. Adding the demuxers suggests video playback tests. Where: [ANALYSIS 6][A6].

## 11. Licences

- <a id="gpl"></a>**GPL, GPLv2, GPL-2.0+**: a "copyleft" licence. Anyone who distributes a GPL program (including inside a device) must
  make its complete source code available, modifications included. GPL-2.0+ also allows using a later licence version. The Linux
  kernel is GPLv2. *Analogy:* a recipe you may change and sell the dish, but every dish must come with the recipe.
  Where: [ANALYSIS 10][A10].
- <a id="kompletny-kod"></a>**Complete source code, derivative work**: GPLv2 (section 3) requires all the source needed to build the
  program, build scripts included. A derivative work is a program built on GPL code. A Linux kernel module is usually considered
  one, hence the question about the `MT7612E_LinuxSTA` sources. Where: [ANALYSIS 10][A10].
- <a id="permisywne"></a>**BSD, MIT, OpenSSL licence**: permissive licences. They allow the code in closed programs as long as the
  authors are credited. A program linked only with such libraries does not have to publish its source. Where: [ANALYSIS 10][A10].

## 12. Polish institutions, law and procedures

- <a id="uke"></a>**UKE** (Urząd Komunikacji Elektronicznej, Office of Electronic Communications): the Polish telecoms regulator.
  Where: [ANALYSIS 12][A12].
- <a id="smji"></a>**SMJI** (System Monitorowania Jakości Internetu, Internet Quality Monitoring System): the UKE system in which a
  consumer receives a probe for a few weeks and a report for complaints. Where: [SMJI 1][S1].
- <a id="pue"></a>**PUE** (Platforma Usług Elektronicznych, UKE's e-services platform): the portal for submitting the application and
  collecting the report. Where: [SMJI 10][S10].
- <a id="profil-zaufany"></a>**Profil Zaufany, qualified signature, XAdES, UPD**: ways of signing electronic documents in Poland.
  Profil Zaufany is the free government e-identity, XAdES is the signature file format (`.xades`), and the UPD (official proof
  of delivery) confirms that a document was collected. Where: [SMJI 10][S10].
- <a id="opz"></a>**OPZ, BIP, TED, single-source award**: the OPZ (description of the subject of the contract) is the tender
  specification, BIP is the Public Information Bulletin, and TED is the EU journal of public procurement notices. A single-source
  award (negotiated procedure without prior publication) is a contract with one supplier and no competition. Where: [SMJI 9][S9].
- <a id="regulamin"></a>**SMJI terms of service (§)**: the rules for using the probe. The key paragraphs for this repo are § 30
  (connection), § 32 (foreign traffic up to 200 kb/s), § 13 and §§ 37–38 (the 1 Gb/s limit) and § 29 (no modifying the software).
  Where: [SMJI 6, protection][S6-protection], [SMJI 10][S10].
- <a id="2015-2120"></a>**EU Regulation 2015/2120**: the EU open internet rules. Article 4(4) allows a certified measurement to serve
  as grounds for a complaint. Where: [SMJI 9][S9].
- <a id="nask"></a>**NASK, OSE**: NASK is a state research institute that runs the Polish educational network for schools (OSE,
  Ogólnopolska Sieć Edukacyjna). Most SMJI probes went to OSE schools. Where: [SMJI 9][S9].
- <a id="rpo"></a>**RPO** (Rzecznik Praw Obywatelskich, the Polish Ombudsman): asked UKE why a probe can only be requested electronically.
  Where: [SMJI 9][S9].

[A1]: ANALYSIS.en.md#1-summary
[A2]: ANALYSIS.en.md#2-archive-contents-and-timeline
[A3]: ANALYSIS.en.md#3-architecture-thin-firmware-logic-from-the-server
[A4]: ANALYSIS.en.md#4-the-role-of-openwrt
[A5]: ANALYSIS.en.md#5-how-the-whitebox-detects-household-traffic
[A6]: ANALYSIS.en.md#6-tests-and-measurement-tools-visible-in-the-code
[A7]: ANALYSIS.en.md#7-resilience-and-updates
[A8]: ANALYSIS.en.md#8-changes-compared-with-upstream-openwrt
[A8-sip]: ANALYSIS.en.md#sip-branch-sippjsip-siprtp
[A9]: ANALYSIS.en.md#9-security-observations
[A10]: ANALYSIS.en.md#10-licences-and-gpl-compliance
[A11]: ANALYSIS.en.md#11-trivia
[A12]: ANALYSIS.en.md#12-context-uke-and-smji
[S1]: SMJI.en.md#1-summary
[S3]: SMJI.en.md#3-hardware-the-whitebox-8-up-close
[S4]: SMJI.en.md#4-installation-from-the-fiberhost-cabinet-to-the-probe
[S5]: SMJI.en.md#5-measurement-results
[S5-report]: SMJI.en.md#what-the-uke-report-looks-like
[S6-qos]: SMJI.en.md#who-took-bandwidth-from-whom-and-is-it-operator-qos
[S6-protection]: SMJI.en.md#how-the-protection-works-and-why-it-did-not-work-here
[S6-plan]: SMJI.en.md#how-to-check-it-with-the-next-probe
[S8]: SMJI.en.md#8-the-1-gbs-limit
[S9]: SMJI.en.md#9-costs-uptake-and-opinions
[S10]: SMJI.en.md#10-how-to-order-a-probe
[S11]: SMJI.en.md#11-trivia
[S12]: SMJI.en.md#12-materials-and-what-was-removed
