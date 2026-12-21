# Technical analysis of the SamKnows Whitebox GPL code (2011–2023)

**Wersja polska:** [ANALYSIS.md](ANALYSIS.md) · The UKE probe in practice: [SMJI.en.md](SMJI.en.md) · Glossary: [GLOSSARY.en.md](GLOSSARY.en.md)

This document describes what is in the archives from <https://files.samknows.com/~gpl/> mirrored in this repository.
It covers how the SamKnows measurement probe ("Whitebox") works, what role OpenWrt plays in it,
and exactly what SamKnows changed compared with the official OpenWrt releases.

> Static code analysis. Nothing was built or run. Paths refer to the `main` branch of this repository,
> and upstream comparisons refer to the history branches described in the [README](README.en.md).
> Every snapshot with a public source is attached there to its exact upstream commit, so SamKnows' changes
> show up directly in the diff of the branch's last commit.
> The code of the measurement tests and of the SamKnows agent is **not** in the archives (see section 3), so some
> conclusions about them are inferred from configuration. Those places are marked with the word "probably".
>
> The analysis may contain mistakes. Comments and corrections: [issues](https://github.com/olekstomek/samknows-gpl-mirror/issues) or a pull request (details in the [README](README.en.md#feedback-and-corrections)).

## Table of contents

1. [Summary](#1-summary)
2. [Archive contents and timeline](#2-archive-contents-and-timeline)
3. [Architecture: thin firmware, logic from the server](#3-architecture-thin-firmware-logic-from-the-server)
4. [The role of OpenWrt](#4-the-role-of-openwrt)
5. [How the Whitebox detects household traffic](#5-how-the-whitebox-detects-household-traffic)
6. [Tests and measurement tools visible in the code](#6-tests-and-measurement-tools-visible-in-the-code)
7. [Resilience and updates](#7-resilience-and-updates)
8. [Changes compared with upstream OpenWrt](#8-changes-compared-with-upstream-openwrt)
9. [Security observations](#9-security-observations)
10. [Licences and GPL compliance](#10-licences-and-gpl-compliance)
11. [Trivia](#11-trivia)
12. [Context: UKE and SMJI](#12-context-uke-and-smji)
13. [How to reproduce the comparisons](#13-how-to-reproduce-the-comparisons)

---

## 1. Summary

- The Whitebox is a **broadband measurement probe** installed in a subscriber's home. Over 12 years (2011–2023)
  SamKnows went through four hardware platforms and five [OpenWrt](GLOSSARY.en.md#openwrt) generations, but **the idea stayed the same**:
  a minimal OpenWrt-based firmware that, after boot, downloads a test package from a SamKnows server
  and sends results back there.
- **OpenWrt is the foundation here, not just the OS.** It provides the [toolchain](GLOSSARY.en.md#buildroot), kernel, drivers, image build system,
  [UCI](GLOSSARY.en.md#uci) configuration, init ([procd](GLOSSARY.en.md#procd)), upgrades (sysupgrade) and the [feed](GLOSSARY.en.md#feed) mechanism. SamKnows adds little code of its own:
  0 to 43 modified or deleted [upstream](GLOSSARY.en.md#upstream) files per firmware version, a dozen or so added patches, and its own package feed.
  Instead of the "router" profile it uses its own `DEVICE_TYPE:=samknows`, so the device
  **is not a router**: no firewall, [NAT](GLOSSARY.en.md#nat), [DHCP](GLOSSARY.en.md#dhcp) server or forwarding.
- The tests (speed, latency, web browsing, video, [VoIP](GLOSSARY.en.md#voip)) **are not part of the firmware**. The firmware only has
  the `dcsclient` client, which activates the unit on a [DCS](GLOSSARY.en.md#dcs) (Data Collection Server), downloads `testpackage.tar.gz`
  into [RAM](GLOSSARY.en.md#ram-flash) (`/tmp/ispmon`) and runs `runonce.sh`. This lets SamKnows change tests without flashing new firmware.
- The most interesting engineering problem is **detecting household traffic** ([cross-traffic](GLOSSARY.en.md#cross-traffic)), so that the probe does not
  measure the line while someone is using it. The solution evolved: from a software [bridge](GLOSSARY.en.md#bridge) and interface counters (2011),
  through [switch](GLOSSARY.en.md#switch) port counters and the [MAC](GLOSSARY.en.md#mac) table (WB8, SamKnows patches from 2020, the first of which was accepted into OpenWrt), to a bridge
  with a 2.5 [GbE](GLOSSARY.en.md#gbe) [WAN](GLOSSARY.en.md#wan) port on [ARM](GLOSSARY.en.md#mips-arm) (WB9+, 2023).
- Exact upstream bases were found for all seven firmwares (section 2), so every SamKnows change
  can be viewed as a diff.
- Security clearly matured: in 2011 there was a shared root password hash and [SSH](GLOSSARY.en.md#ssh) password login, in 2016 [telnet](GLOSSARY.en.md#telnet)
  was enabled unconditionally, and in 2023 there are SSH keys only, [failsafe](GLOSSARY.en.md#failsafe) disabled, no console,
  diagnostic tools removed, [A/B](GLOSSARY.en.md#ab) boot with automatic fallback, and kernel crash reporting via [pstore](GLOSSARY.en.md#pstore).

## 2. Archive contents and timeline

| Directory / branch | File date | Device | Platform | OpenWrt base (exact commit) | Kernel |
|---|---|---|---|---|---|
| `openwrt_wr741nd_20110501` / `wr741nd` | 2011-11-03 | TP-Link TL-WR741ND | Atheros AR7240, MIPS 24Kc | trunk **r26878** (2011-05-11), `0da640d` in [openwrt/archive](https://github.com/openwrt/archive) | 2.6.37.6 |
| `openwrt_wr1043nd_20110501` / `wr1043nd` | 2011-11-03 | TP-Link TL-WR1043ND | Atheros AR9132 | trunk **r26878** | 2.6.37.6 |
| `openwrt_wr741ndv4_20130502` / `wr741ndv4` | 2013-05-02 | TP-Link TL-WR741ND v4 | Atheros AR9331 | trunk **r31467** (2012-04-24), `4ef95be` | 3.3.3 |
| `openwrt_wdr3600_20131104` / `wdr3600` | 2013-11-04 | TP-Link TL-WDR3600 | Atheros AR9344 + AR8327 switch | **12.09 Attitude Adjustment** r35631–r35673 (Feb 2013), `1f7d9b7` | 3.3.8 |
| `openwrt_skwb8_gpl` / `skwb8/samknows_firmware1` | 2017-03-21 | **SamKnows Whitebox 8** (SK-WB8) | MediaTek MT7621 (2× MIPS 1004Kc, 880 MHz), 128 MB RAM, 16 MB SPI NOR, Wi-Fi MT7602 + MT7612 | **15.05 Chaos Calmer** `04d677e` (2016-01-12) + 34 SamKnows commits | 3.18 |
| `skwb8_uboot` / `skwb8_uboot` | 2016-10-25 | Whitebox 8 | MT7621 | [U-Boot](GLOSSARY.en.md#uboot) `U-Boot-1_1_3` (`2893ecb`, 2005) from the Ralink/MediaTek [SDK](GLOSSARY.en.md#sdk) | – |
| `skwb8_v5` / `skwb8_v5` | 2023-09-05 | Whitebox 8, firmware "5" | MT7621 | **LEDE 17.01**, `v17.01.2-48-g66b071f` (2017-08-01) | 4.4 |
| `skwb9p`, `skwb9p_v2` / `skwb9p` | 2023-06-30, 2023-09-05 | **SamKnows Whitebox 9+** (`samknows,whitebox-v9plus`) | MediaTek MT7622 (2× Cortex-A53), 1 GB RAM, 128 MB SPI-NAND, Wi-Fi 6 MT7915, 2.5 GbE WAN (RTL8221 [PHY](GLOSSARY.en.md#phy)), 4 [LAN](GLOSSARY.en.md#lan) ports (MT7531) | **OpenWrt main** `c3322cf` (2022-11-02, between 22.03 and 23.05) | 5.15 |
| `sip_client`, `sip_server` / `sip/pjsip-siprtp` | 2023-03-30 | (any) | – | pjproject `siprtp.c` sample, [SVN](GLOSSARY.en.md#svn) r5035 (`b20d77c`) | – |
| `gpl_linked_tests_20111101` | 2011-11-03 | (older Whiteboxes) | – | – | – |
| `docs/` | 2012, 2024 | – | – | Whitebox [GPL](GLOSSARY.en.md#gpl) notice and the "SamKnows Router Agent v6.1" open source notice (already Cisco-branded) | – |

The bases were found by comparing trees (file hashes) with every upstream commit in the relevant period and picking the commit
with the fewest differences. For the SVN archives the revision is recorded in `.svn/entries`. For WB8 (2016) the archive contains
a real git repository whose shallow base `9d45714` has a tree **identical** to upstream `04d677e`.

The file dates are misleading. For example, `openwrt_wr741ndv4_20130502` is based on trunk from April 2012, and the 2023 `skwb8_v5`
sits on LEDE 17.01 from 2017 (with patches from 2020). Firmware in the field is therefore several years older than its publication date.

```mermaid
timeline
    2011 : TL-WR741ND, TL-WR1043ND : OpenWrt trunk r26878, kernel 2.6.37 : dcsclient in C (v1.10)
    2012-2013 : TL-WR741ND v4, TL-WDR3600 : trunk r31467 and 12.09 AA, kernel 3.3
    2015-2016 : Whitebox 8 (MT7621) : 15.05 Chaos Calmer, kernel 3.18 : git repo, own feed, dcsclient in shell
    2017-2023 : Whitebox 8 firmware 5 : LEDE 17.01, kernel 4.4 : MT7530 patches (2020), hardening
    2022-2023 : Whitebox 9+ (MT7622, ARM64) : OpenWrt main 11.2022, kernel 5.15 : A/B, pstore, 2.5 GbE
```

## 3. Architecture: thin firmware, logic from the server

The best backend analogy: the firmware is like a **base image with a JVM and a small launcher**, and the tests are
a **JAR downloaded from a config server on every start**. The DCS acts as config server, artifact repository
and results ingestion endpoint at the same time.

### What is in the firmware

| Element | Where | Role |
|---|---|---|
| `/etc/init.d/pm` | `files/` (2011–2013), `samknows` feed (2016) | procd/rc.common init script. Sets up the crontab and starts `setup.sh`. |
| `setup.sh` | `/etc/setup.sh`, later `/usr/lib/samknows/setup.sh` | Syncs the clock, asks for the DCS address, activates the unit, downloads the test package. |
| `dcsclient` | `/usr/sbin/dcsclient` | DCS protocol client: activation, package version, package download, results and log upload. |
| `unit_specific` | `/etc/unit_specific` | Model "profile": model name, interfaces to collect MAC addresses from, status LED, WAN/LAN interface, Wi-Fi interfaces. |
| `udhcpcrestart.sh`, `reboot.sh` | `/usr/sbin`, `/usr/lib/samknows` | [Watchdogs](GLOSSARY.en.md#watchdog): DHCP renewal, weekly reboot. |

### From power-on to tests

```mermaid
sequenceDiagram
    participant WB as Whitebox (setup.sh + dcsclient)
    participant NTP as ntp.samknows.com (HTTP)
    participant DIR as dcs.samknows.com
    participant DCS as Selected DCS server
    WB->>WB: random delay 0–59 s, LED blinks every 100 ms
    WB->>NTP: GET /?tz=UTC&fmt=new (plain HTTP)
    NTP-->>WB: current time, date -s
    WB->>DIR: GET /dcs?model=skwb8&mac=…&mac1=… (HTTPS)
    DIR-->>WB: DCS host name
    WB->>DCS: GET /activate?v=2&mac=…
    DCS-->>WB: X-Unit-ID / unit id
    WB->>DCS: GET /version?current=… (X-Unit-ID header)
    DCS-->>WB: package version + URL
    WB->>DCS: download testpackage.tar.gz
    WB->>WB: unpack into /tmp/ispmon, run runonce.sh
    Note over WB: tests run from RAM on the schedule from the package
    WB->>DCS: POST /submit (results from /tmp/output)<br/>(POST /log only in the 2011–2013 dcsclient)
```

Details worth noting:

- **Time over plain HTTP before [TLS](GLOSSARY.en.md#tls) starts.** Cheap routers have no [RTC](GLOSSARY.en.md#rtc), so after boot they think it is 1970,
  and no TLS certificate validates with that date. SamKnows solves this chicken-and-egg problem with an HTTP request
  to `ntp.samknows.com`, then checks that the time is later than `1206316800` (24 March 2008).
- **Random delay** `sleep $(($RANDOM % 60))` spreads out requests from thousands of probes after, for example, a power
  cut in a whole neighbourhood (protection against the "[thundering herd](GLOSSARY.en.md#thundering-herd)" effect).
- **The LED is the user interface**: blinking every 100 ms means working, every 250 ms means error, steady means activated.
- **Everything lives in RAM.** The test package, results and keys go to `/tmp`, so they are downloaded again after a reboot.
  The flash does not wear out and the firmware stays generic.
- **How `dcsclient` evolved:**
  - 2011 (v1.10) is a C binary using OpenSSL. It generates an [RSA](GLOSSARY.en.md#rsa) key pair for the unit and exchanges public keys with the DCS
    (`X-Unit-PublicKey`, `X-DCS-PublicKey` headers). It has encrypted upload options (`-S`, `-L`), and checks the certificate
    and that the CN matches the host name.
  - 2012–2013 (v1.11) is a newer version of the same program, built with a newer toolchain (Linaro GCC 4.6 instead of 4.5).
  - 2016 (WB8) is a **340-line shell script built on curl** (`feeds/samknows/samknows_base-files/src/usr/sbin/dcsclient`).
    Activation `v=2` relies only on MAC addresses, and the RSA key exchange is gone. Uploads carry the
    `X-Encrypted: false` header and rely solely on TLS.
- The agent of newer generations (2024, "SamKnows Router Agent v6.1") is probably written in C++, judging by its libraries. Its licence notice in `docs/` shows
  boost 1.84, ZeroMQ (cppzmq, azmq), protobuf, curl with nghttp2 (HTTP/2), OpenSSL 3, ffmpeg 6.1, mdns, croncpp,
  spdlog, fmt, toml11, with [musl](GLOSSARY.en.md#libc) as the C library. The name points to an agent built into ISPs' routers. Its code is not
  in the GPL archives, because it is a separate, closed program.

## 4. The role of OpenWrt

In this project OpenWrt is **the whole "operating system plus image factory"**. SamKnows does not write its own Linux
distribution. It takes a specific OpenWrt commit, adds a few patches and its own packages, and builds the image like any OpenWrt user.

An analogy for someone from the Spring and Maven ecosystem:

| OpenWrt | Java/Spring equivalent | How SamKnows uses it |
|---|---|---|
| OpenWrt buildroot (`make world`) | Maven plus a plugin that builds a Docker image | Builds the toolchain (uClibc, later musl), kernel, packages and the flash image. In WB8 v5 a custom step `lmap/lmap-tools.sh` is hooked into `make world`. |
| `.config` and `diffconfig` | `pom.xml` and Maven profiles | WB9+ has `.config.base` plus two "profiles": `.config.production` and `.config.recovery`. One tree produces two images. |
| feeds (`feeds.conf`) | artifact repositories (Nexus) with pinned versions | Own `samknows` feed (Bitbucket, later private GitHub `SamKnows/skopenwrt_packages`) and a fork of the `packages` feed (`openwrt_packages`, later the public [SamKnows/lede_packages](https://github.com/SamKnows/lede_packages)). Versions are pinned to commits (`^hash`), so builds are reproducible. |
| `files/` directory | `src/main/resources` overriding default files | In 2011–2013 all SamKnows logic lived in `files/`: scripts, `dcsclient`, network config, `passwd`, SSH keys and CAs. |
| `DEVICE_TYPE` and `DEFAULT_PACKAGES` | choosing a starter (e.g. `spring-boot-starter-web` versus batch) | SamKnows defines `DEVICE_TYPE:=samknows` with `DEFAULT_PACKAGES.samknows:=odhcp6c` instead of the `router` profile. The image has no firewall, dnsmasq, odhcpd, ppp or wpad. The same trick appears in WB8 (2016) and WB9+ (2023). |
| UCI and `board.d` | `application.yml` generated on first boot | `02_network` creates the board's network config (bridge, VLANs, Wi-Fi with [source routing](GLOSSARY.en.md#routing-zrodlowy)). `03_system` and `04_system` set the host name `SKWB8-<mac>` or `SKWB-<mac>`. `99_add_factory_ip` adds a service address. |
| procd and `/etc/init.d` | bean lifecycle, `@PostConstruct` | `pm`, `bootcount` (resets the U-Boot failed-boot counter), `gro` (`ethtool -K eth0 gro off`), cron. |
| `sysupgrade` and `platform.sh` | deployment strategy (rolling, blue/green) | WB8 has a `recovery` partition in NOR, WB9+ has A/B on [UBI](GLOSSARY.en.md#ubi) volumes with a trial boot. Details in section 7. |
| OpenWrt SDK | a separate module built against a shared BOM | `CONFIG_SDK=y` plus a `target/sdk/Makefile` patch that adds `staging_dir/target` to the SDK. The closed agent is probably built separately against this SDK, outside the GPL tree. |
| opkg | package manager | The "No repositories" commit empties `distfeeds.conf`. The device installs nothing from OpenWrt repositories. |

### How much SamKnows changes OpenWrt

Very little. The history branches in this repository show it directly:

| Firmware | Changed upstream files | Added to the tree |
|---|---|---|
| WR741ND / WR1043ND (2011) | 0 (apart from build leftovers in `scripts/config`) | `files/`, [libpcap](GLOSSARY.en.md#libpcap) patch, `.config` |
| WR741ND v4 (2013) | 0 | `files/`, `.config` |
| WDR3600 (2013) | 2 (`netfilter.mk`, `config-3.3`) | `files/`, `feeds.conf` |
| WB8 (2016) | 34 commits, described in section 8 | board [DTS](GLOSSARY.en.md#dts), `samknows` feed |
| WB8 v5 (2023) | 37 modified and 6 deleted compared with LEDE 17.01 (plus 12 added patches and files) | `lmap/`, MT7530 patches, umdns, iproute2 |
| WB9+ (2023) | 19 modified compared with OpenWrt main (plus 15 added patches and files) | DTS, U-Boot, fstools and Ethernet patches |

### What SamKnows contributed back to OpenWrt

- **SK-WB8** support landed in OpenWrt in May 2016 ([openwrt-devel, PATCHv1–v10](https://lists.openwrt.org/pipermail/openwrt-devel/2016-April/015241.html)
  by Andrew Yong). The file `target/linux/ramips/dts/mt7621_samknows_whitebox-v8.dts` is still in OpenWrt today
  (also in the 2022 `skwb9p` tree), so a WB8 can run vanilla OpenWrt
  ([hardware table](https://openwrt.org/toh/samknows/sk-wb8)).
- **Salvatore Mesoraca (SamKnows)** wrote MT7530 switch driver patches in 2020 (`arl_table`, `reset_mibs`,
  `flush_arl_table`). The first one is upstream as commit `2a43ab4` "ramips: add arl_table support for MT7530"
  (2020-06-17).
- **Alexander Couzens** (lynxis), a well-known OpenWrt developer, worked on WB9+ (2022). He wrote the 2.5 GbE Ethernet
  patches and the `fstools` changes that allow two `rootfs_data` volumes for A/B. At the time of this analysis upstream
  OpenWrt has no DTS for the Whitebox 9+.

## 5. How the Whitebox detects household traffic

A speed measurement only makes sense when nobody at home is using the line. Otherwise the result is too low
and the household's Netflix stutters. So the probe needs to know how much traffic others generate (cross-traffic).
There are four solutions here:

```mermaid
flowchart LR
    A["2011-2013 WR741ND (v1, v4)<br/>software bridge br-lan = eth0 + eth1<br/>interface counters from /proc/net/dev"] --> B["2011-2013 WR1043ND, WDR3600<br/>all switch ports in VLAN 1<br/>switch port counters, Wi-Fi in monitor mode"]
    B --> C["2016-2023 WB8<br/>MT7530 switch without VLANs<br/>MIB counters + MAC table (ARL)<br/>Wi-Fi as client via WPS"]
    C --> D["2023 WB9+<br/>bridge br-wan = 2.5 GbE WAN + lan1-4<br/>traffic through the ARM CPU"]
```

1. **2011–2013: bridge and counters.** `files/etc/config/network` on the WR741ND (v1 from 2011 and v4 from 2013) joins the LAN (`eth0`)
   and WAN (`eth1`) ports into one bridge with DHCP. The probe sits **inline** between the modem and the home devices, and all traffic
   passes through the CPU. In its `WR741ND` variant, the program `gpl_linked_tests_20111101/pcap/pcap.c` does not use libpcap
   for wired interfaces (`eth0`, `eth1`, `br-lan`): every 5 s (`SAMPLERATE`) it reads the interface byte counters from `/proc/net/dev`
   (function `execprocdev()`) and writes the throughput in bytes per second to `<file>_tx` and `<file>_rx`. There libpcap
   (promiscuous mode, `SNAPLEN 60`, i.e. headers only) is used for Wi-Fi: the program switches the card to [monitor mode](GLOSSARY.en.md#tryby-wifi), scans
   networks (`PCAPWIFISCAN;…`) and counts packets on the channel; on older platforms (e.g. WRT54GL, ALIX) it also counts wired traffic.
   The patch `package/libpcap/patches/300-fix-heavy-cpu-utilization.patch` changes how `pcap-linux.c` waits for packets (`poll`).
   Its name suggests that without it, capturing put a heavy load on the weak CPU.
2. **2011–2013: switch.** On the WR1043ND (RTL8366RB switch) and WDR3600 (AR8327) all ports are in one [VLAN](GLOSSARY.en.md#vlan),
   and the CPU only has DHCP on `eth0`. Household traffic is switched in hardware and never reaches the CPU, so the probe reads
   the switch port ([MIB](GLOSSARY.en.md#mib)) counters. `pcap.c` confirms this for the WR1043ND: its `WR1043ND` variant runs
   `swconfig dev rtl8366rb port 0 show` every 5 s and computes throughput from `IfInOctets` and `IfOutOctets` of port 0
   (function `execswconfig()`). There is no such code for the WDR3600, so there it is only probable. On the WDR3600 both Wi-Fi radios are in `monitor` mode, passively observing the air.
3. **2016–2023: WB8.** The MT7621 has a built-in MT7530 switch. `02_network` disables VLANs and puts ports 0–4
   and the CPU into one group. To let the agent read the switch, SamKnows:
   - builds `swconfig` as a static library `libswlib.a` with the `swlib.h` header (commit "swconfig: build an independent static library"),
   - in 2020 adds reading of the **MAC address table ([ARL](GLOSSARY.en.md#arl))**, i.e. which devices are behind which port,
     and **MIB counter reset** to the driver.
   Wi-Fi comes on top: two radios (2.4 and 5 GHz) join the home router as a **client** via **[WPS](GLOSSARY.en.md#wps)**
   (`skwps` and `/etc/rc.button/wps`), each with its own routing table (`ip rule add from <ip> table wlan2g`,
   patches `netifd/010-ipv4_routes` and `iproute2/950-wlan_tables`). This lets a test run specifically over 2.4 GHz Wi-Fi,
   5 GHz or the cable. The default Wi-Fi mode in WB8 v5 is nevertheless `monitor` (`mac80211.sh`).
4. **2023: WB9+.** All ports (`eth0` = 2.5 GbE WAN through the RTL8221 PHY and `lan1`–`lan4` from the MT7531 switch)
   form the `br-wan` bridge. This is the 2011 idea again, but on a dual-core ARM with 1 GB of RAM.
   Household traffic again passes through the CPU, so plain Linux interface counters are enough.
   The 2.5 GbE WAN port probably allows measuring lines faster than 1 Gb/s. The LAN switch is, however, connected to the CPU
   via 1 Gb/s RGMII, so total household traffic through the probe is probably limited to about 1 Gb/s.
   This matches the [ThousandEyes](GLOSSARY.en.md#thousandeyes) help pages: the Whitebox 9+ (`skwb9p`, 2023) measures up to 2.5 Gb/s download
   and 1 Gb/s upload ([Whitebox Model Specs](https://docs.volunteers.thousandeyes.com/help-center/your-whitebox/whitebox-model-specs)).

Analogy: it is like checking database load before starting a batch job. First (2011) every query goes through
one server and you count its traffic, then (2011–2020) you read ready-made counters from `pg_stat`, and finally (2023) you get
a server strong enough to sit in the path of every query again.

## 6. Tests and measurement tools visible in the code

The actual test code is not published, but it can be partly reconstructed from configuration and two older programs.

| Test / tool | Evidence | What it does |
|---|---|---|
| **webget** (web browsing) | `gpl_linked_tests_20111101/webget/webget.c` (author: Raghu P.V., 2011, v1.15) | Multi-threaded (pthreads and libcurl): downloads a page, parses the HTML, fetches embedded objects and measures time and throughput. Output format is `WEBGETMT;time;OK;host;time_us;bytes;speed;objects;streams`. Semicolon-separated records are the SamKnows results format. |
| **pcap** (household traffic, Wi-Fi scan) | `gpl_linked_tests_20111101/pcap/pcap.c` | Described in section 5. The `#ifdef` branches reveal earlier platforms: **Linksys WRT54GL, WRT160NL, Netgear WNR3500L with DD-WRT and PC Engines ALIX**. |
| **VoIP / [IMS](GLOSSARY.en.md#ims)** | `sip_client/`, `sip_server/` (2023, GPL-2.0) | `siprtpjitter_client/server` on pjsip: a SIP call with RTP media, measuring latency, [jitter](GLOSSARY.en.md#jitter) and loss. Supports [UDP](GLOSSARY.en.md#udp), [TCP](GLOSSARY.en.md#tcp), TLS + SRTP and 3GPP mediasec (RFC 3329), [DSCP](GLOSSARY.en.md#dscp) marking (CS6 for voice by default) and an IMS realm (default `samknows.com`). Used to test operators' voice services. |
| **Video** | `openwrt_packages` fork, commit "Adapt ffmpeg to our needs" | Adds **[FLV](GLOSSARY.en.md#hls)** and **HLS** demuxers to `ffmpeg-custom`, so it is probably used for video playback tests (YouTube, HLS). Router Agent v6.1 also contains ffmpeg. |
| Throughput | WB8 `.config`: `iperf3` | Classic TCP and UDP test. |
| Path | `mtr`, `traceroute` (own package in the feed) | Route tracing and per-hop loss. |
| Kernel drop diagnostics | `kmod-drop_monitor` (WB8 v5 `.config`); the `dropwatch` package has been in the SamKnows feed since 2016, but no `.config` enables it | Tells line loss apart from loss inside the probe itself. |
| Traffic emulation and generation | `kmod-netem`, `kmod-pktgen` | In-kernel packet generator and delay emulation, probably for calibration and lab tests. |
| [UPnP](GLOSSARY.en.md#upnp) | `libminiupnpc` | Probably reads the external address and WAN counters from the home router (IGD). |
| Mobile links | `kmod-usb-net-qmi-wwan`, `cdc-mbim`, `cdc-ncm`, `huawei-cdc-ncm`, `hso`, `rndis`, `usb-modeswitch`, `uqmi`, `umbim`, `comgt` | WB8 supports 3G/4G USB modems, so it can also measure mobile internet. |
| [mDNS](GLOSSARY.en.md#mdns) | `umdns` with SamKnows patches, announcing on `wan` | Discovery of the probe on the home network, probably by an app. |

## 7. Resilience and updates

The probe sits in a stranger's home, with no technician, for years. Each generation adds self-healing mechanisms:

| Period | Mechanism |
|---|---|
| 2011 | Cron reruns `setup.sh` every 5 minutes. Every day at 6:00 `udhcpcrestart.sh` pings the gateway and restarts `udhcpc` if needed. |
| 2016 (WB8) | At 6:10 `reboot.sh` runs `reboot -f` if uptime exceeds 7 days. `bootcount` in the U-Boot environment is reset after a successful boot. The published `skwb8_uboot` (1.1.3) increments it on every boot (`lib_mips/board.c`), and once it exceeds 3 it boots from `recovery_offset` (0xDE0000 by default, i.e. right after the `firmware` partition, at the start of the 1.8 MB `recovery` partition in NOR). After 6 attempts the counter goes back to zero. The reset button no longer triggers failsafe. The `factory` partition (radio calibration, MAC) becomes writable. |
| 2023 (WB8 v5) | Failsafe disabled in `preinit`, no login on the serial console (`inittab`), U-Boot `bootdelay=0` set from the test package. |
| 2023 (WB9+) | **A/B on UBI**: `a_fit`/`b_fit` volumes and separate `a_rootfs_data`/`b_rootfs_data`. A new image goes to the other slot and boots once as a trial (`ab_try`). If it does not come up, U-Boot returns to the old slot, and as a last resort boots the `recovery` image (initramfs). **pstore/ramoops**: a kernel panic log survives the reboot in RAM (deflate-compressed). When U-Boot sees an entry (`pstore check`), it boots recovery with the `samknows_pstore-reporter` package, which probably sends a crash report. Holding reset at boot starts recovery, and holding it for 22 s starts an endless [TFTP](GLOSSARY.en.md#tftp) image download loop. |

Analogy: A/B with a trial boot is a **blue/green deployment with automatic rollback after a failed health check**,
and pstore is a **flight recorder** that explains what happened after a crash.

## 8. Changes compared with upstream OpenWrt

### 2011–2013 (WR741ND, WR1043ND, WR741ND v4, WDR3600)

Upstream is almost untouched, and everything is in `files/`:

- network: on the WR741ND and WR741ND v4 a bridge `eth0 eth1` with DHCP, on the WR1043ND and WDR3600 one VLAN for all switch ports;
  on the WR741ND, WR1043ND and WR741ND v4 also the alias `10.98.11.62/24`,
- `dropbear` on port **2222** with root password login (all four), SamKnows `authorized_keys` (WR741ND, WR1043ND, WR741ND v4), own `passwd`/`shadow`,
- Wi-Fi: on the WR741ND `sta` mode to the network `WR741ND-OpenWrt`, on the WDR3600 both radios in `monitor` mode,
- `netfilter.mk` (WDR3600): automatic loading of the `ipt-core`, `conntrack`, `nat`, `nathelper` modules is disabled,
  because the device does not route, and conntrack costs CPU and adds latency,
- `libtree.so` (WDR3600): a binary library of BST, RB and AVL trees, probably an agent dependency.

### 2016 (WB8, 34 commits by Cristian Morales Vega)

The full history is in the `skwb8/samknows_firmware1` branch. The key commits:

| Commit | What it does |
|---|---|
| ralink: add support for SamKows Whitebox 8 | board DTS `SK-WB8.dts`, image profile |
| Use SamKnows specific network configuration | `02_network`: `wan` on `eth0` (DHCP, DHCPv6), `wlan2g` and `wlan5g` with metrics |
| Set packages | `DEVICE_TYPE:=samknows`, `DEFAULT_PACKAGES.samknows:=odhcp6c` |
| Optimize for 1004kc / ramips: add mips16 support | `-march=1004kc` and MIPS16, i.e. smaller and faster code on the MT7621 |
| swconfig: build an independent static library | `libswlib.a` for the agent |
| Build libwpa_ctrl.a | wpa_supplicant control library for `skwps` |
| Handle WPS button / Support 2 WiFi in one network | WPS pairing and per-radio source routing |
| Disable-modules-autoloading, Disable AUDIO_SUPPORT | modules loaded on demand only, audio removed |
| Disable Reset button as a failsafe mode trigger, Remove unused button actions | no failsafe from the button |
| Make the factory partition writable, Create /etc/fw_env.config | access to the `factory` partition and U-Boot environment |
| Set root password, Add authorized_keys, Change SSH daemon port to 2222, Enable telnet unconditionally | service access, described in section 9 |
| No repositories, Set SamKnows banner, Change hostname, Git everything | housekeeping |

### 2023 (WB8 v5, compared with LEDE 17.01.2-48)

Outside `files/`, `lmap/` and `.config`, `git diff` covers 55 paths (37 modified, 6 deleted, 12 added). The key changes:

- hardening: no console login (`inittab`), failsafe disabled (`preinit`), dropbear on 2222 **key-only**
  (`PasswordAuth off`, `RootPasswordAuth off`),
- `sysctl.conf`: router settings removed (`ip_forward`, conntrack), because the device is a host, not a router,
- **tools removed from the image**: the archive's `files/` directory has 15 symlinks to `/ispmon/removed-tools/…`
  in place of `gdb`, `gdbserver`, `strace`, `tcpdump`, `socat`, `netcat`, `dd`, `xxd`, `hexdump`, `objdump`, `strings`, `opkg`,
  `fwtool`, and even `dropbear` and `openvpn`. In the image the symlinks override the real binaries. The script
  **`lmap/lmap-tools.sh`**, run after the image is built, checks that none of them slipped through and packs the originals into
  `removed-tools.tgz`. (These symlinks point outside the tree, so on `main` and the `skwb8_v5` branch of this mirror they are plain files holding
  the target path, e.g. `skwb8_v5/files/usr/bin/dd` contains `/ispmon/removed-tools/dd`. They show up as symlinks in the original
  `skwb8_v5.tar.gz`, e.g. `tar -tvzf skwb8_v5.tar.gz | grep removed-tools`, and on the `skwb8_v5` branch of SamKnows/lede_source.) The tools only
  appear on the system when the test package from the server provides them. The same script adds a step to the package that
  sets `bootdelay 0` in U-Boot on firmware version 4 ("Prevent u-boot access"),
- MT7530 switch: ARL read, MIB reset and per-port ARL flush (patches from 2020),
- `libpcap`: ring buffer rounding fix (backport from libpcap 2017),
- `umdns`: announcing on the `wan` interface, plus SRV query and timeout patches,
- `hostapd`: exports `libwpa_client.so`, and `mac80211.sh` sets `mode=monitor` by default,
- `recovery` partition in the DTS and host name `SKWB8-<mac>`.

### 2023 (WB9+, compared with OpenWrt main c3322cf)

Outside `files/` and `.config` the diff covers 34 paths (19 modified, 15 added):

- `mt7622-samknows-whitebox-v9plus.dts`, image profile with FIT, UBI and a recovery image (initramfs),
- U-Boot 2022.10: `435-add-samknows-whitebox-v9plus.patch` (A/B environment, pstore, boot menu), MT7531 CPU port,
  `fdt chosen` command; v2 adds `231-cmd-pstore-ensure-pstore-commands-don-t-overflow.patch`,
- kernel 5.15: 2500base-x support in `mtk_eth_soc` ("base2500 hack"), SGMII speed change, a debug patch,
- `fstools`: configurable `rootfs_data` name (for A/B), `nand.sh` and `platform.sh` for A/B sysupgrade,
- `dropbear`: port 2222, keys only, `shadow` with a locked root password (`root:*`),
- `busybox cron` starts even without crontabs, probably because the agent adds jobs later,
- `DEVICE_TYPE:=samknows`, `wpad-basic-wolfssl` removed from the MT7622 default packages,
- SDK with `staging_dir/target` for building the agent outside the tree,
- banner "samknows PERFORMANCE MONITORING, SW: Whitebox 9+ Build" and host name `SKWB-<mac>`.

### Package feeds

- **2011–2013, the SVN `packages` feed** (branches `feeds/<device>/packages`): apart from line endings (CRLF) in a few patch files
  the feed is identical to upstream. The only real SamKnows change is on the WDR3600: `libs/curl/Makefile` gets
  `--with-ca-path=/etc/ssl/certs/`. curl then looks for CA certificates in the directory where the firmware has
  `AddTrust_External_Root.pem` and its hash link (`157753a5.0`).
- **2011–2013, the `luci` feed**: identical to `contrib/package` in openwrt/luci. The only difference is an expanded `$Id$` keyword.
- **2016, `openwrt_packages`** (fork on Bitbucket) and **2017–2022, [SamKnows/lede_packages](https://github.com/SamKnows/lede_packages)**
  (branches `lede_packages/skwb8_v5` and `lede_packages/skwb9p`). The `feeds/packages` content in the 2023 archives is identical
  to the commits pinned in `feeds.conf`. SamKnows commits (all by Cristian Morales Vega):
  "Add traceroute", "Add dropwatch" (2016), "ffmpeg: add FLV and HLS support", "Fix Boost build", "Add psmisc package",
  "Add jq package" (2017) and "curl: remove dependency on the ca-bundle" (2022, WB9+).

### WB8 U-Boot (branch `skwb8_uboot`)

Compared with upstream U-Boot 1.1.3 from 2005, the diff has 87 modified files, 227 added and 3487 removed.
This is a typical [SoC](GLOSSARY.en.md#soc) vendor SDK: all unrelated boards and architectures cut out, an `rt2880` board added
with MT7621 support (DDR3, SPI flash, switch), and configuration in `.config` (`MT7621_ASIC_BOARD`, `MT7621_CPU_880MHZ`,
`ON_BOARD_1024M_DRAM_COMPONENT`). SamKnows or the vendor added a `bootcount` counter to `lib_mips/board.c` that boots the `recovery` partition after more than 3 failed boots (section 7).

### SIP (branch `sip/pjsip-siprtp`)

Both programs grew out of the pjproject sample `pjsip-apps/src/samples/siprtp.c` (SVN r5035 from 27 March 2015; the SamKnows files
still carry the header `$Id: siprtp.c 5035 …`). The branch's second commit shows what SamKnows added: argument parsing
(old and new CLI), error codes, TLS/SRTP with mediasec, DSCP, server daemon mode, CMake, and jitter and loss statistics.

## 9. Security observations

Observations from the code, without testing a live device:

- **2011–2013: shared credentials in the image.** `files/etc/passwd` (WR741ND) and `files/etc/shadow` (WDR3600) contain
  a root password hash in [MD5-crypt](GLOSSARY.en.md#hash) format (`$1$…`). The WR741ND, WR1043ND and WR741ND v4 archives share the same hash,
  so it was probably common to every probe of those generations.
  Dropbear on port 2222 accepts root password login. MD5-crypt is easy to crack on GPUs today.
- **2016 (WB8): telnet enabled unconditionally.** The commit "Enable telnet unconditionally" replaces the upstream logic
  "telnet only while root has no password" with plain `login`. A root password is set in the image.
- **Time over plain HTTP.** Someone on the network path can supply a fake time, and certificate validation depends on time.
- **Server trust model.** The DCS delivers an archive that the probe unpacks and runs as root (`runonce.sh`).
  The code shows no package signature or certificate [pinning](GLOSSARY.en.md#pinning). Integrity therefore rests only on TLS
  and trusted certificate authorities (on WB8 the `ca-certificates` package plus SamKnows' own "SamKnows Ltd Root CA").
  In the 2016 `dcsclient` the server's response (the package URL) goes into `eval`. This adds no extra risk,
  since the server can run any code anyway, but it shows that the DCS has full control over the probe.
- **The 2011 CA store.** `files/etc/ca-bundle.crt` holds only two certificates: **AddTrust External CA Root**
  (expired on 30 May 2020, which broke many embedded devices at the time) and **SamKnows Ltd Root CA**
  (RSA 2048, SHA-1 signature, valid from 2010 to 2030).
- **2023: clear hardening.** SSH keys only on port 2222, locked root password (WB9+), no console login,
  failsafe disabled, `bootdelay=0`, diagnostic tools removed and no opkg repositories.
- **Physical access still helps.** The WB9+ U-Boot has a menu and a TFTP path when reset is held, and the code shows
  no FIT image signature verification. Someone holding the device can probably boot their own image.
  This is typical for network hardware and usually welcome for OpenWrt enthusiasts.
- **Privacy.** The WR741ND (v1 and v4) and WB9+ sit inline in the household traffic path, and that traffic passes through their CPU,
  so technically they see all of it. The published `pcap.c` only counts bytes and packets (60-byte headers, no payload).
  The WB8 can read the list of device MAC addresses from the switch ARL table. What the test package actually collects
  cannot be checked, because its code is not public.

## 10. Licences and GPL compliance

- `docs/GNU_License.pdf` is the notice shipped with the Whitebox. GPL sources can be downloaded from `files.samknows.com/~gpl/`
  or ordered on CD (GBP 5 plus postage) from `gplsource@samknows.com`. The offer is valid for three years after the last device shipment.
  After the Cisco acquisition, the "Open Source Used In SamKnows Router Agent v6.1" notice (2024) directs source code requests
  to a Cisco form (linked in the PDF), quoting the document's reference number.
- The 2011–2013 archives also contain `dl/` with upstream source tarballs (kernel, GCC, packages), which makes the build easier to reproduce.
- **What the archives lack:**
  - `dcsclient` (2011–2013) is a binary only. It is a userspace program linked with OpenSSL (OpenSSL licence, not GPL),
    so it does not need sources.
  - The test package (`ispmon`) and the agent are absent. They are separate programs, and building them through the SDK
    reinforces that boundary.
  - In the WB8 archive (2017) the `samknows` feed has only Makefiles and scripts, and `feeds.conf` points the feed itself to a private
    repository (`bitbucket_script:SamKnows/openwrt_packages.git`). The sources of `skwps` are private too, but it is a userspace
    program linked with `libwpa_ctrl` ([BSD](GLOSSARY.en.md#permisywne) licence), so the GPL does not cover it.
  - **The `MT7612E_LinuxSTA` kernel module (WB8, 2016–2017): a possible GPL compliance gap.** Evidence from the `openwrt_skwb8_gpl` archive:
    - `.config` builds the package into the image: `CONFIG_PACKAGE_kmod-MT7612E_LinuxSTA=y`.
    - `feeds/samknows/MT7612E_LinuxSTA/Makefile` builds the `mt7662e_sta.ko` module, loaded at boot (`AutoLoad 91`),
      from sources in a private repository: `PKG_SOURCE_URL:=bitbucket_script:SamKnows/MT7612E_LinuxSTA.git`,
      commit `54d3ff21253dc4e543576fb4b5168caf6d2d2422`, version `301102`. The Makefile has no `PKG_LICENSE` field.
    - The archive has no `dl/` directory and no other copy of these sources (checked against the full file list of the archive).

    A module loaded into the Linux kernel is usually considered a derivative work of the GPL-2.0 kernel, so its sources should be
    part of the "complete source code" under section 3 of the GPLv2. It is not known on what terms MediaTek gave this driver to
    SamKnows, so this is a technical assessment, not a legal one. The simplest way to clear it up is to ask SamKnows (now Cisco)
    for these sources through the channel in the GPL offer. The 2023 archives cannot show whether the driver is still used,
    because they lack the whole `samknows` feed (below). The `mac80211.sh` patches in `skwb8_v5` suggest a mac80211-based driver
    (such as the open mt76), but that is only a hint.
  - The 2023 archives (`skwb8_v5`, `skwb9p`) **have no `samknows` feed at all** (`samknows-base-files`,
    `samknows_pstore-reporter`, `samknows_recovery-upgrade-nand`). `feeds.conf` points to it in the private repository
    `git@github.com:SamKnows/skopenwrt_packages.git` (commit `3df4a7d` in `skwb8_v5`, `8f0645e` in `skwb9p`, `9a7cc7a` in `skwb9p_v2`).
    These are probably scripts and configuration, so the GPL may not cover them, but without them the image cannot be reproduced 1:1.
- `sip_client` and `sip_server` are explicitly **GPL-2.0**. It is not only linking with pjsip (GPL or commercial licence):
  both files are modifications of the pjproject `siprtp.c` sample, which is itself GPL-2.0+.
  This is the same reason Orange had to publish the code of its "WiFi Calling" app.
- `gpl_linked_tests` (webget, pcap) links with libcurl (MIT licence) and libpcap (BSD licence), and the files have no licence header.
  The name suggests SamKnows publishes them as a precaution, because on older platforms they were linked with libraries from the GPL firmware.

## 11. Trivia

- **The same service address for 12 years:** `10.98.11.62/24` is an alias in the WR741ND network config (2011), in the WB8 `02_network` (2016)
  and in WB9+ `99_add_factory_ip` (2023, "only for board validation").
- **Copy-paste traces:** the WB8 WPS script drives `tp-link:blue:wlan2g/5g` LEDs, which exist on the TP-Link Archer C7 (AC1750)
  but not on the WB8, whose LEDs are named `twsz:green:*`. The `twsz` prefix probably refers to the [ODM](GLOSSARY.en.md#odm) manufacturer T&W (Shenzhen). Two clues support this: `twsz.com` is the domain
  of Shenzhen Gongjin Electronics (T&W), and the MAC prefix of the 2025 [UKE](GLOSSARY.en.md#uke) probe (`24:0B:88`) belongs to its Taicang T&W factory
  ([SMJI.en.md](SMJI.en.md#3-hardware-the-whitebox-8-up-close)).
- **The SamKnows feed reveals the hardware fleet:** it has profiles `ac1750`, `ac1750v2` (TP-Link Archer C7), `wdr3600`, `wdr4900`
  (a PowerPC TP-Link), `turris` (CZ.NIC router) and `skwb8`. `pcap.c` adds the WRT54GL, WRT160NL, WNR3500L and ALIX.
- **"Git everything":** one of the 34 commits removes almost all of `.gitignore` (only `/feeds/packages` and `/feeds/samknows` remain).
  As a result the WB8 repository versions `.config`, `feeds.conf`, `files/` and `package/feeds`, i.e. the whole build configuration.
- **The cut-off date `1206316800`** in `setup.sh` is 24 March 2008. Probably not by chance, as SamKnows was founded in 2008.
- **WB8 upstream:** SK-WB8 support went through **10 patch versions** on openwrt-devel in April 2016. Later upstream fixes
  include 2022 ("fix booting on Samknows SK-WB8", Piotr Dymacz) and 2024 (Wi-Fi frequency, Mieczysław Nalewaj).
  Both authors have Polish names. The DTS was also touched later by general `ramips` clean-ups (most recently in June 2025).
- **`gro off`:** the WB8 disables Generic Receive Offload on `eth0`. [GRO](GLOSSARY.en.md#gro) merges packets in the kernel, which distorts measurements
  (timings, packet counts and what pcap sees).
- **Cisco:** SamKnows was acquired by Cisco on 12 September 2023 ([Cisco](https://www.cisco.com/c/en/us/about/corporate-strategy-office/acquisitions/samknows.html)).
  The "SamKnows Router Agent v6.1" notice from October 2024 is already a Cisco document.
- **"lmap":** the directory name in WB8 v5 probably refers to the IETF [LMAP](GLOSSARY.en.md#lmap) standard (Large-Scale Measurement of Broadband
  Performance, RFC 7594), which describes exactly this kind of probe.
- **A closed Wi-Fi driver next to mt76 (2016):** the WB8 image contains both `kmod-mt76` and the closed MediaTek `MT7612E_LinuxSTA`
  driver in client mode, with the parameters of two cards (MT7602 and MT7612) written into `MYCFLAGS`. The 2016 upstream patch
  works around the problem differently: it patches the ID of the MT7602EN device, which shows up as a 7612.

## 12. Context: UKE and SMJI

UKE (the Polish Office of Electronic Communications) is building the **Internet Quality Monitoring System ([SMJI](GLOSSARY.en.md#smji))**, in which consumers get
free probes connected to their home router ([UKE: project information](https://www.uke.gov.pl/gfx/uke/userfiles/_public/informacje_o_projkecie_smji.pdf)).
In June 2025 the President of UKE signed a document recommending certification of the SamKnows system, prepared with Lodz University
of Technology and the company Rateart ([UKE](https://uke.gov.pl/en/newsroom/smji-signing-of-the-document-recommending-the-awarding-of-a-certificate-to-the-samknows-system,404.html)).
In September 2026 the media described the distribution of "Whitebox 8+" devices
([Telepolis](https://www.telepolis.pl/wiadomosci/uke-pomiar-szybkosci-internetu-urzadzenie),
[Spider's Web](https://spidersweb.pl/2026/09/uke-mierniki-internet-za-darmo-wniosek.html)).

The code alone does not show which firmware runs in UKE's probes. The closest candidates are `skwb8_v5` (Whitebox 8)
and `skwb9p_v2` (Whitebox 9+). On a device they can be told apart by the host name (`SKWB8-<mac>` or `SKWB-<mac>`), the banner
and the file `/etc/samknows/firmwareversion`.

The probe borrowed from UKE in 2025 is the SK-WB8+ model ("Samknows Whitebox 8.0", [FCC ID](GLOSSARY.en.md#fcc) 2AGPP-SKWB8V3) with the same port layout
as the WB8 on an MT7621, so the closest code is `skwb8_v5` (profile `sk-wb8`). ThousandEyes lists the Whitebox 8+ under a separate
model code `skwb8p` and the year 2022, so this probe's firmware may differ from the published `skwb8_v5`
([Whitebox Model Specs](https://docs.volunteers.thousandeyes.com/help-center/your-whitebox/whitebox-model-specs)). [SMJI.en.md](SMJI.en.md) describes the test of that probe,
30 days of results, an experiment with traffic that bypasses the probe, the 1 Gb/s limit, and the costs and reception of SMJI.

## 13. How to reproduce the comparisons

Every snapshot with a public source is attached to upstream in this repository's branches:

```sh
git clone https://github.com/olekstomek/samknows-gpl-mirror && cd samknows-gpl-mirror
git fetch origin 'refs/heads/*:refs/remotes/origin/*'

# firmware: the last commit = SamKnows changes (without feeds/)
git diff --stat origin/wdr3600~1 origin/wdr3600
git diff --stat origin/skwb8_v5~1 origin/skwb8_v5
git diff --stat origin/skwb9p~2 origin/skwb9p~1        # skwb9p compared with OpenWrt main c3322cf
git diff --stat origin/skwb9p~1 origin/skwb9p          # skwb9p -> skwb9p_v2
git log --oneline origin/skwb8/samknows_firmware1 | head -35   # 34 SamKnows commits and the base commit (copy of 04d677e)

# feeds, U-Boot and SIP
git diff origin/feeds/wdr3600/packages~1 origin/feeds/wdr3600/packages -- libs/curl/Makefile
git log --oneline -i --author=samknows origin/lede_packages/skwb8_v5 origin/lede_packages/skwb9p
git diff --stat origin/skwb8_uboot~1 origin/skwb8_uboot | tail -1
git diff -w --stat origin/sip/pjsip-siprtp~1 origin/sip/pjsip-siprtp
```

The base was found by counting, for each upstream commit in the period, the number of differing paths
(`git diff --no-renames --raw <commit> <snapshot> | wc -l`) and picking the minimum. For SVN working copies the starting point
was the revision in `.svn/entries`, and for SIP the `$Id:` header in the files.
