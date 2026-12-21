# The UKE probe (SMJI) in practice: a Whitebox 8+ on a T-Mobile line over the Fiberhost network

[Wersja polska](SMJI.md) · [GPL code analysis](ANALYSIS.en.md) · [Glossary](GLOSSARY.en.md)

> This write-up may contain mistakes. Comments and corrections: [issues](https://github.com/olekstomek/samknows-gpl-mirror/issues) or a pull request (details in the [README](README.en.md#feedback-and-corrections)).

[ANALYSIS.en.md](ANALYSIS.en.md) describes the code SamKnows publishes under the GPL. This document looks at the same hardware
from the user's side. It records a 30-day test of a probe borrowed from UKE (the Polish telecoms regulator) in August and
September 2025, an experiment that tried to "drag down" a measurement, and a summary of the costs, uptake and reception of the
Internet Quality Monitoring System (SMJI, System Monitorowania Jakości Internetu). All materials (photos, screenshots,
daily results, UKE documents) are in [`docs/smji/`](docs/smji/). The UKE documents themselves are in Polish.

## Contents

1. [Summary](#1-summary)
2. [Test timeline](#2-test-timeline)
3. [Hardware: the Whitebox 8+ up close](#3-hardware-the-whitebox-8-up-close)
4. [Installation: from the Fiberhost cabinet to the probe](#4-installation-from-the-fiberhost-cabinet-to-the-probe)
5. [Measurement results](#5-measurement-results)
6. [Can a measurement be manipulated? Downloading next to the probe](#6-can-a-measurement-be-manipulated-downloading-next-to-the-probe)
7. [How much traffic and power the probe uses](#7-how-much-traffic-and-power-the-probe-uses)
8. [The 1 Gb/s limit](#8-the-1-gbs-limit)
9. [Costs, uptake and opinions](#9-costs-uptake-and-opinions)
10. [How to order a probe](#10-how-to-order-a-probe)
11. [Trivia](#11-trivia)
12. [Materials and what was removed](#12-materials-and-what-was-removed)
13. [Sources](#13-sources)

## 1. Summary

- **Test:** 11 August to 10 September 2025, a T-Mobile fibre service on the Fiberhost network built under the [POPC](GLOSSARY.en.md#popc) programme,
  with a 600/600 Mb/s contract (now 940/940 Mb/s with the same operator). The probe was borrowed out of curiosity and for testing,
  not as part of a dispute with the operator.
- **Result:** on average **620.42 Mb/s** download and **637.02 Mb/s** upload; the "normally available" speed (reached 80% of the time)
  was 617.74 and 637.07 Mb/s. The line delivered more than the contract promises in 1,108 of 1,111 tests. The three tests below
  600 Mb/s are two results from the experiment described below and one with an unknown cause.
- **Hardware:** a SamKnows Whitebox 8+ (model SK-WB8+, [FCC ID](GLOSSARY.en.md#fcc) 2AGPP-SKWB8V3). It belongs to the WB8 family on a MediaTek MT7621,
  and the closest code in this repository is the `skwb8_v5` branch (profile `sk-wb8`).
- **Answer to the experiment's question:** yes, the probe has a mechanism against household traffic. The [UKE](GLOSSARY.en.md#uke) terms require that
  foreign traffic on the probe's [WAN](GLOSSARY.en.md#wan) interface stays below 200 kb/s, otherwise the test is postponed. The mechanism only sees
  traffic that passes through the probe, though. Downloading a file on a laptop plugged into the operator's router next to the probe
  pulled the result from a typical ~622 down to **567.78 Mb/s**, and the probe did not notice. The drop was small because the probe's
  test opens many [TCP](GLOSSARY.en.md#tcp) connections and took about 90% of the line from the laptop. Operator [QoS](GLOSSARY.en.md#qos) is not needed to explain this,
  although one experiment cannot rule it out. Traffic that does flow through the probe is handled as the terms say: the home
  network plugged in behind the probe caused long blocks without tests on working days.
- **1 Gb/s limit:** the terms allow measuring lines up to 1 Gb/s, and the probe has 1 [GbE](GLOSSARY.en.md#gbe) ports. Such a port carries at most
  about 941 Mb/s of TCP data, so a 940/940 line cannot be measured with any headroom, and faster lines not at all.
- **Costs and uptake:** the project cost PLN 20.95 million, including a PLN 12.6 million (net) single-source contract with SamKnows.
  The plans were 4,000 and later 20,000 probes. From July to December 2025, **51 private individuals** borrowed one
  (plus 4,581 kits for schools via [NASK](GLOSSARY.en.md#nask)). The trade press is critical of the project.
- **Cost to the user:** the probe, shipping and return are free. The probe draws about 4 W and, on a 600/600 line, moves on the order
  of 1 TB of data per month.

## 2. Test timeline

| Date (Polish time) | Event |
|---|---|
| 25 Jul 2025 | The President of UKE signs the [SMJI](GLOSSARY.en.md#smji) certificate ([`certyfikat_smji.pdf`](docs/smji/dokumenty/certyfikat_smji.pdf)). The application form from the [PUE](GLOSSARY.en.md#pue) portal in the author's materials was generated on the same day. |
| 7 Aug 2025 | Email from UKE: application accepted, the probe will come by courier at UKE's cost, return 14 days after receipt. Attached: terms, privacy notice, installation guide and return instructions ([section 10](#10-how-to-order-a-probe)) |
| 7 Aug 2025 | Photo of the Fiberhost cabinet the line is connected to (section 4) |
| 11 Aug 2025, 13:12–13:13 | First measurements in the UKE report (upload 13:12, download 13:13) |
| 5 Sep 2025, 18:12–18:14 | Experiment: downloading a file on a laptop plugged into the operator's router (section 6) |
| 8 Sep 2025, 13:39 | Email to the Global Express courier asking for a pickup and a return label (as UKE's return instructions say) |
| 8 Sep 2025, about 20:40 | The probe is moved from the operator's router to a TP-Link [switch](GLOSSARY.en.md#switch) managed by Omada (section 7) |
| 8–9 Sep 2025 | Reading the probe's traffic counters in the Omada controller (section 7) |
| 9 Sep 2025, 07:13 | Last measurement, then the probe is returned |
| 11 Sep 2025, 12:45 | PUE notification "Odebrano dokument" (document received): the certified measurement report and cover letter from UKE (one day after the measurement period ended, [report preview](#what-the-uke-report-looks-like)). It must be collected within 14 days. |
| 11 Sep 2025 | The SMJI panel shows "no measurement data for this probe number" for 10 Sep ([PDF](docs/smji/pomiary/smji-brak-danych-po-zwrocie.pdf)) |

## 3. Hardware: the Whitebox 8+ up close

| | |
|---|---|
| <img src="docs/smji/img/01-front.jpg" width="420" alt="Whitebox 8+ front"> | <img src="docs/smji/img/02-top.jpg" width="300" alt="Whitebox 8+ from above, four antennas"> |
| Front: POPC/EU stickers, SamKnows and UKE logos, LEDs (power, 2.4 and 5 GHz Wi-Fi, [WPS](GLOSSARY.en.md#wps), [LAN](GLOSSARY.en.md#lan)/WAN, USB). The UKE asset sticker is blurred. | Four external antennas |
| <img src="docs/smji/img/03-rear-ports.jpg" width="420" alt="Rear: ports"> | <img src="docs/smji/img/04-rear-ports-close.jpg" width="420" alt="Rear: ports close up"> |
| Rear: USB 2.0, WPS, Reset, LAN1–LAN4, WAN, power, on/off switch. WAN (green), LAN1 (white) and power are connected. | All Ethernet ports are 1 GbE |
| <img src="docs/smji/img/05-bottom-label.jpg" width="420" alt="Bottom: rating label"> | <img src="docs/smji/img/06-box-labels.jpg" width="420" alt="Box labels"> |
| Label: "Samknows Whitebox 8.0, Model: SK-WB8+, DC 12 V 2 A", FCC ID 2AGPP-SKWB8V3, IC 20838-SKWB8V3, HVIN AP-MSM001-0034. S/N and [MAC](GLOSSARY.en.md#mac) blurred. | Box: model SK-WB8+ and the UKE sticker "SMJI-Whitebox 8+". MAC, S/N and probe ID blurred. |
| <img src="docs/smji/img/07-psu-on-device.jpg" width="300" alt="Power supply on the probe"> | <img src="docs/smji/img/08-psu-label.jpg" width="300" alt="Power supply close up"> |
| Power supply YJS024W-1202000E (12 V, 2 A) with an interchangeable plug: US pins plus a European adapter | Power supply in the socket |

What this tells us:

- **Model and platform.** The label says "Whitebox 8.0"; the box and UKE call it "Whitebox 8+". The SamKnows blog announced
  this model as "Same Whitebox, new antennas" (the page now redirects to [ThousandEyes](GLOSSARY.en.md#thousandeyes), so this could not be re-checked). The ThousandEyes
  help pages list the Whitebox 8+ as model code `skwb8p`, released in 2022, measuring up to 1 Gb/s in both directions
  ([Whitebox Model Specs](https://docs.volunteers.thousandeyes.com/help-center/your-whitebox/whitebox-model-specs)). The older SK-WB8 (FCC ID 2AGPP-SK-WB8V2) has a MediaTek MT7621A
  (2 [MIPS](GLOSSARY.en.md#mips-arm) cores, 880 MHz), 128 MiB [RAM](GLOSSARY.en.md#ram-flash), 16 MiB flash, MT7603E (2.4 GHz) and MT7612E (5 GHz) Wi-Fi, 1×WAN and 4×LAN 1 GbE
  and USB 2.0 ([TechInfoDepot](https://techinfodepot.shoutwiki.com/wiki/SamKnows_SK-WB8), [fcc.report](https://fcc.report/FCC-ID/2AGPP-SK-WB8V2)).
  SamKnows' own 2016 code (`CONFIG_RT_FIRST_CARD=7602` in the `MT7612E_LinuxSTA` driver) and the author of WB8 support in [OpenWrt](GLOSSARY.en.md#openwrt)
  ("MT7602EN device ID (shows up as 7612)") point to an MT7602 for 2.4 GHz rather than an MT7603E, though.
  The port layout in the photos is the same. The `skwb8_v5` branch has exactly one profile for this family:
  `Device/sk-wb8` in `target/linux/ramips/image/mt7621.mk` with the [DTS](GLOSSARY.en.md#dts) file `SK-WB8.dts`.
  The firmware version the UKE probe ran cannot be determined from the outside, but the closest code is `skwb8_v5`
  (see [ANALYSIS.en.md, section 12](ANALYSIS.en.md#12-context-uke-and-smji)).
- **Manufacturer.** The probe's MAC prefix (`24:0B:88`) belongs to Taicang T&W Electronics ([maclookup](https://maclookup.app/macaddress/240b88)),
  a factory of the Shenzhen Gongjin Electronics group, whose domain is `twsz.com` ([twsz.com](https://twsz.com/en/about/layout.html)).
  This backs up the lead in [ANALYSIS.en.md](ANALYSIS.en.md#11-trivia): the WB8 LEDs in the code are named `twsz:green:*`.
- **The power supply** is a global product: a US plug with a European adapter and markings for many markets (including UL, CE, GS
  and Singapore's Safety Mark).

## 4. Installation: from the Fiberhost cabinet to the probe

| | |
|---|---|
| <img src="docs/smji/img/13-fiberhost-cabinet.jpg" width="300" alt="Fiberhost cabinet"> | <img src="docs/smji/img/12-setup-tmobile-fiberhost.jpg" width="420" alt="T-Mobile router, probe and Fiberhost ONT"> |
| A Fiberhost street cabinet. According to the author of the test, this is the [OLT](GLOSSARY.en.md#olt-ont) serving the line. | From the left: T-Mobile router, Whitebox 8+ and the Fiberhost ONT (black box with the fibre input) |

<img src="docs/smji/img/11-speedtest-laptop.jpg" width="320" alt="Speedtest on a laptop">

A check with Speedtest during installation, on a laptop plugged into a probe LAN port: 626.10 Mb/s download, 639.39 Mb/s upload, 6 ms ping, T-Mobile server.

```mermaid
flowchart LR
    OLT["Fiberhost OLT<br/>(street cabinet)"] -- "fibre (POPC)" --> ONT["Fiberhost ONT"]
    ONT --> R["T-Mobile router"]
    R -- "LAN" --> S["Whitebox 8+<br/>(WAN port)"]
    S -- "LAN" --> O["Omada home network<br/>(many devices)"]
    R -. "Wi-Fi" .-> W["devices on the<br/>router's Wi-Fi"]
    R -- "LAN, cable<br/>(experiment only)" --> L["laptop"]
    S -. "hourly test" .-> T["SMJI test servers"]
```

This is how the probe was connected for almost the whole test: its WAN port straight into the operator's router, as § 30 of the terms
requires. The installation guide in the box says the same ([`instrukcja_instalacji_whitebox_8plus.pdf`](docs/smji/dokumenty/instrukcja_instalacji_whitebox_8plus.pdf),
step 3): unplug all other wired devices from the router and plug them into the probe's LAN1–LAN4 ports. According to the guide,
the USB port is disabled. Behind the probe, in its LAN port, sat the rest of the home network managed by Omada, with many devices, including the
computer used day to day. Some devices also used the T-Mobile router's Wi-Fi, and that traffic bypassed the probe.
The laptop was plugged straight into the probe only for the Speedtest and for measuring power draw during a transfer; for the experiment
in section 6 it went into the router, next to the probe. For the last day the probe was moved to a TP-Link switch inside the home network
to read its traffic counters in Omada (section 7). From then on nothing flowed through it.

The probe **does no [NAT](GLOSSARY.en.md#nat) and no routing**. It works like a plain unmanaged switch with a small computer attached. In the WB8 firmware
(`target/linux/ramips/base-files/etc/board.d/02_network`, board `sk-wb8`) all ports of the MT7530 switch (WAN, LAN and CPU) are
in one group without [VLANs](GLOSSARY.en.md#vlan), so frames between WAN and LAN are switched in hardware. The probe itself is just one host on that network
and gets its address from the [DHCP](GLOSSARY.en.md#dhcp) server of the router in front of it (`network.wan.proto='dhcp'`). It has no firewall, NAT or
DHCP server (details in [ANALYSIS.en.md, section 5](ANALYSIS.en.md#5-how-the-whitebox-detects-household-traffic)). Devices behind the probe are
therefore on the same network as the T-Mobile router, as if the probe were not there. If the network behind the probe has its own
gateway with NAT (a separate subnet, e.g. 192.168.0.x instead of the router's 192.168.1.x), that gateway does the translation, not the probe.

Trivia: both the line and the probe here were paid for by the Digital Poland Operational Programme (POPC). The Fiberhost network
was built under POPC axis I (broadband networks) and SMJI under axis II (public e-services). T-Mobile sells its service on someone
else's network through [wholesale access](GLOSSARY.en.md#hurt). UKE checks whether wholesale prices on POPC networks leave room for competitors with
a "[margin squeeze](GLOSSARY.en.md#margin-squeeze)" test (tool description from 2021:
[`test_margin_squeeze_popc_opis_narzedzia_2021.pdf`](docs/smji/dokumenty/test_margin_squeeze_popc_opis_narzedzia_2021.pdf)).

## 5. Measurement results

Aggregate results from the UKE report of 11 Sep 2025 (measurement period 11 Aug – 10 Sep 2025, 600/600 Mb/s contract):

| Speed | Download | Upload |
|---|---:|---:|
| Minimum | 543.90 Mb/s | 620.62 Mb/s |
| Maximum | 636.21 Mb/s | 638.25 Mb/s |
| Normally available (80% of the time) | 617.74 Mb/s | 637.07 Mb/s |
| Average | 620.42 Mb/s | 637.02 Mb/s |
| Number of tests | 552 | 559 |

![Hourly results](docs/smji/wykresy/pomiary-godzinowe.en.svg)

All 1,111 hourly results are in [`raport-godzinowy-utc.csv`](docs/smji/pomiary/raport-godzinowy-utc.csv),
and the daily summaries from the SMJI panel are in [`docs/smji/pomiary/`](docs/smji/pomiary/) (18 PDFs, with the probe ID hidden).

Observations:

- **The operator gives some headroom.** Download tops out at ~622.8 Mb/s and upload at ~637.2 Mb/s, 3.8% and 6.2% above the contract.
  That is typical: the speed limiter ([shaper](GLOSSARY.en.md#shaper)) is set a little above the contract value so that, after protocol overhead,
  the customer sees the full 600 in Speedtest. Upload is remarkably flat (half of the tests fall within a 0.06 Mb/s range).
- **Test order.** In most hours the upload test ends at :12 and the download test at :13 (the end time of the test).
- **The report's times are [UTC](GLOSSARY.en.md#utc), although nothing says so.** The experiment's result from 18:14 Polish time appears in the report
  and on the panel chart as 16:14. Annex 1 to the terms says the time is recorded "according to the measuring device's local time".
  OpenWrt sets the time zone to `UTC` by default (`package/base-files/files/bin/config_generate` in the `skwb8_v5` branch),
  so the "device's local time" is UTC. The charts in this document are converted to Polish time.
- **Not every hour has a test.** There were 691 hourly slots between the first and the last test, and 552 download tests (80%).
  The SMJI panel always shows "Failed attempts: 0", so a skipped test does not count as a failure. The fewest tests were on
  25–29 Aug (8–15 per day), and most were at night (section 6).
- **Download was measured 552 times and upload 559 times.** The report gives no reason, but the hourly data shows where the gap of 7 comes from.
  546 hours have both results. 13 hours have only upload (usually at :12), and the download that should follow a minute later
  is missing. 6 hours are the other way round: only download, each time at :14, a minute later than usual. 13 − 6 = 7.
  So upload and download are two separate tests in the same cycle, and each can be stopped or skipped on its own.
  The simplest explanation is the same [cross-traffic](GLOSSARY.en.md#cross-traffic) mechanism (section 6): if someone at home started a transfer between the upload
  and the download test, only the download was lost. A download delayed by one minute in hours without an upload fits the
  "pause and retry" description. This is an inference from the data, because the test logic is in the closed `testpackage.tar.gz`.
  Server-side validation discarding some results cannot be ruled out either.
- **The lowest result (543.90 Mb/s, 1 Sep at 11:13)** has no known cause. The second and third lowest come from the experiment in section 6.
  According to the ThousandEyes documentation, cross-traffic is checked before and during a test, and the test stops once it crosses
  the threshold. The probe only sees traffic that passes through it, though (section 6). Had a download started on a device behind
  the probe in that minute, the test should have stopped and would not be in the report. A download on a device on the router's Wi-Fi
  or plugged straight into the router would go unnoticed and lower the result, as in the experiment. Causes on the operator's or
  the test server's side are also possible. The upload in the same hour (636.81 Mb/s) is typical, so only the download dropped.
  Without logs from that minute the cause cannot be established.

Screenshots from the SMJI panel (Plotly charts saved from a browser and a phone):

| | | |
|---|---|---|
| <img src="docs/smji/zrzuty/smji-pobieranie-2025-08-16.png" width="300" alt="SMJI panel: download 16 Aug"> | <img src="docs/smji/zrzuty/smji-wysylanie-2025-08-16.png" width="300" alt="SMJI panel: upload 16 Aug"> | <img src="docs/smji/img/14-smji-web-phone.jpg" width="160" alt="SMJI panel on a phone, 5 Sep"> |
| 16 Aug: download (axis starts at 612 Mb/s) | 16 Aug: upload (axis starts at 636.5 Mb/s) | 5 Sep on a phone: the drop to 567.78 Mb/s |

### What the UKE report looks like

The report arrives on the PUE portal as a PDF with an electronic signature file (`.xades`). In this test it had 28 pages.
Below are the first, second and last pages. The name, address, public IP address and case number are covered with a grey box.

| | | |
|---|---|---|
| <img src="docs/smji/zrzuty/raport-uke-1.png" width="300" alt="UKE report, page 1"> | <img src="docs/smji/zrzuty/raport-uke-2.png" width="300" alt="UKE report, page 2"> | <img src="docs/smji/zrzuty/raport-uke-3.png" width="300" alt="UKE report, page 28"> |
| Page 1: report identifier (case number), generation date, measurement period, public IP address with a date, number of tests and the line details from the application | Page 2: contract parameters, aggregate results and the start of the list of all tests | Page 28: legal information |

Worth noting:

- **The report lists every test.** After the aggregate results comes the full list: time and speed for each of the 552 download
  and 559 upload tests. The file [`raport-godzinowy-utc.csv`](docs/smji/pomiary/raport-godzinowy-utc.csv) was built from it.
- **Times without a time zone.** The first test is listed at 11:13, while it was 13:13 in Poland. It is the same UTC as in the panel.
- **One IP address with a date.** Table 1 lists the public IP address of the tests with the date 12 Aug 2025, although testing started
  on 11 Aug. The address lets the operator tie the report to a specific service.
- **A typo in a certified document:** table 1 says "dowlnoad".
- **The report gives no verdict.** It puts the numbers next to the contract speeds but does not say whether the service met the
  contract. The last page explains that the report can be used in a complaint and that the assessment compares the results in
  item 3 with the contract values. At the same time UKE notes that the user's environment also affects speed, so the operator
  may show that the service met the contract despite negative results.

## 6. Can a measurement be manipulated? Downloading next to the probe

### What was done

For almost the whole test the probe's WAN port was plugged straight into the T-Mobile router, with the Omada home network behind it
(diagram in section 4). It measures roughly every hour, at the same minute. On 5 Sep 2025 at 18:12–18:14 a large file was downloaded on a laptop
plugged by cable into another LAN port of the same router, next to the probe. The laptop's traffic did not pass through the probe at all.

| | | |
|---|---|---|
| <img src="docs/smji/zrzuty/menedzer-zadan-1.png" width="300" alt="Task Manager 18:12"> | <img src="docs/smji/zrzuty/menedzer-zadan-2.png" width="300" alt="Task Manager 18:13"> | <img src="docs/smji/zrzuty/menedzer-zadan-3.png" width="300" alt="Task Manager 18:14"> |
| 18:12: the laptop downloads at about 350 Mb/s on average (peaks up to ~620), with a dip to ~60 Mb/s for about 12 s | 18:13: a dip to ~50 Mb/s for about 9 s | 18:14: a dip to ~45 Mb/s for about 9 s |

The values are read off the Task Manager graphs (each covers the last 60 s), so they are approximate.

### Result

| 5 Sep (Polish time) | Download | Upload |
|---|---:|---:|
| 16:00 hour | 622.70 Mb/s (16:13) | 637.15 Mb/s (16:13) |
| 17:00 hour | **589.25 Mb/s** (17:13) | 636.84 Mb/s (17:12) |
| 18:00 hour | **567.78 Mb/s** (18:14) | **634.73 Mb/s** (18:13) |
| 19:00 hour | no test | no test |
| 20:00 hour | 620.60 Mb/s (20:13) | 636.06 Mb/s (20:12) |
| 30-day median | 622.68 Mb/s | 637.14 Mb/s |

The 18:14 test came out 8.8% below the median and went into the certified report without any note.
The 17:13 result is also lower. The download may already have been running then, but the screenshots only cover 18:12–18:14.
There is no test at 19:00, so in that hour the probe postponed or skipped the test.

### Who took bandwidth from whom, and is it operator QoS?

The drop was small even though the laptop was pulling hundreds of Mb/s. The numbers add up without any QoS, though. During the test
the probe got 568 Mb/s and the laptop fell to ~50 Mb/s. Together that is about 615–620 Mb/s, which is what the operator's shaper
lets through (~622.8 Mb/s, section 5). The line was full and the probe took about 90% of it. Two ordinary TCP mechanisms are enough:

1. **Number of connections.** The SamKnows test opens many parallel TCP connections (the `threads` field in the data description,
   Annex 1 to the terms). TCP shares a link roughly equally between connections, not between devices. An analogy from a payment system:
   if a pool of 9 database connections serves queries in turn and the settlement service holds 8 of them, settlement gets about
   8/9 of the throughput even though nobody gave it priority.
2. **Latency ([RTT](GLOSSARY.en.md#rtt)).** According to the [OPZ](GLOSSARY.en.md#opz), SMJI test servers sit at Polish [internet exchange points](GLOSSARY.en.md#ixp) (the terms say "a neutral point of the network"), a few milliseconds from the subscriber. A connection
   with a shorter RTT grows its TCP window faster and recovers faster after each packet loss, so it wins the router queue against
   a connection to a more distant server.

The laptop's dips last about 9–12 s, roughly how long one test runs at full speed according to the Omada counters (section 7).
The screenshots show at least two such windows. One of them may be the upload test: when the probe saturates the upstream direction,
the laptop's TCP acknowledgements ([ACKs](GLOSSARY.en.md#ack)) wait in the router queue and its download slows down too.

QoS on the operator's side, for example priority for the test servers' addresses, is possible, but this experiment neither needs it
nor can tell it apart from plain TCP. The laptop was downloading one file and did not fill the line on its own (about 300–350 Mb/s
on average), so the competition for the probe was weak. The [plan for the next probe](#how-to-check-it-with-the-next-probe)
describes how to settle it.

### How the protection works and why it did not work here

The mechanism exists and is described in the e-service terms (§ 32 item 3, translated):

> Network traffic not related to the measurement does not exceed 200 kb/s in either direction (uplink/downlink) on the WAN
> interface of the Measuring Device. If network traffic not related to the measurement exceeds this threshold, the Agent will not
> start the measurement until the next attempt provided for in the Measurement Schedule.

SamKnows documentation (now Cisco ThousandEyes) adds details: if foreign traffic exceeds the threshold before or during a test,
the test stops, the agent waits a short while (about a minute) and tries again, and after five more failed attempts it abandons
the whole cycle until the next scheduled test ([ThousandEyes](https://docs.volunteers.thousandeyes.com/help-center/your-whitebox/test-interruption-cross-traffic),
[SamKnows](https://samknows.zendesk.com/hc/en-gb/articles/360001852117-What-to-do-if-your-Whitebox-isn-t-collecting-data-Cross-traffic)).

```mermaid
flowchart TD
    A["Schedule: hourly test"] --> B{"Foreign traffic on the probe's WAN<br/>above 200 kb/s?"}
    B -- no --> C["Test: many TCP connections,<br/>upload first, then download"]
    B -- yes --> D["Pause about 1 min<br/>and retry"]
    D --> B
    D -- "after 5 retries" --> E["Cycle skipped until the next hour<br/>(panel: fewer tests, 0 failures)"]
    C --> F["Result in the report"]
```

The key phrase is **"on the WAN interface of the Measuring Device"**. The probe counts the traffic that flows through it:
on the WB8, the port counters of the MT7530 switch, for which SamKnows added MAC table reading and counter reset to OpenWrt
([ANALYSIS.en.md, section 5](ANALYSIS.en.md#5-how-the-whitebox-detects-household-traffic)). A laptop plugged into the operator's
router bypasses the probe, so its traffic is invisible to it. A backend analogy: it is like a rate limiter that counts requests
on only one instance behind a load balancer. Traffic arriving through another entry point never reaches it.

The probe has two more possible ways to see the rest of the home, and neither worked:

- **[UPnP](GLOSSARY.en.md#upnp) IGD.** The firmware contains `libminiupnpc` (ANALYSIS.en.md, section 6), so the probe could ask the router for whole-line
  counters. UPnP was most likely on (by default) on the T-Mobile router. Had the agent used those counters, the test with the laptop
  pulling several hundred Mb/s would have been postponed, yet it ran. So it looks like the agent does not use UPnP to detect traffic
  (or the router does not report line counters over IGD).
- **Wi-Fi radios.** On WB8 v5 the radios run in `monitor` mode by default (ANALYSIS.en.md, section 5), so the probe could listen to
  traffic on the air. The laptop's cable is just as invisible to the radio as it is to the switch, and nothing in the data suggests
  that the probe reacted to devices on the router's Wi-Fi.

**Does the probe broadcast its own Wi-Fi network?** According to the [GPL](GLOSSARY.en.md#gpl) code, no. In the `skwb8_v5` branch SamKnows changed the default
configuration in `package/kernel/mac80211/files/lib/wifi/mac80211.sh`: it removed the `mode=ap` access point with [SSID](GLOSSARY.en.md#ssid) `LEDE`
(and `disabled=1` along with it) and put `mode=monitor` in its place. So the radio is on, but in [monitor mode](GLOSSARY.en.md#tryby-wifi) it only listens and
sends no [beacon](GLOSSARY.en.md#beacon) frames. Such a probe does not show up in a Wi-Fi analyser, not even as a hidden network, because a hidden network
also sends beacons, just with an empty SSID. In the older firmware (`skwb8/samknows_firmware1`, 2017) the default interface is
`mode sta`, a client with no network configured, which broadcasts nothing either. The only way to another configuration is the WPS
button (`files/etc/rc.button/wps`), which turns the radio into a client (`mode=sta`) of the home router and works only when the agent
creates the file `/tmp/samknows/enable_wps`. The test author's observation, with no new network in the analyser, matches the code.
Caveat: the UKE probe most likely ran newer WB8+ firmware (`skwb8p`), whose GPL sources are not on the SamKnows site.

The test logic lives in the closed `testpackage.tar.gz` downloaded from the server, so the GPL code cannot settle which of these
sources the agent really uses.

A small curiosity: the 18:14 result is one minute later than the usual :13. There are 35 download tests out of 552 that ended at :14 or later (32 at :14 and 3 at :15), and their
median is slightly lower (619.9 instead of 622.7 Mb/s). This may be a trace of a pause and retry, but the report cannot confirm it.

### When the probe postponed tests

![Test calendar](docs/smji/wykresy/pomiary-kalendarz.en.svg)

The missing hours are not spread evenly. At weekends the probe measured 88% of hours (169 of 192), on working days 77% (383 of 499).
Most gaps are a few long blocks on working days: 12 Aug from 14:00 to midnight, 25–27 Aug from the morning or midday to midnight,
and 28–29 Aug for most of the day. The blocks end at midnight, and at night the probe measures normally.

The same in aggregate, by hour of day:

![Tests per hour](docs/smji/wykresy/pomiary-wg-godziny.en.svg)

The SMJI panel still shows "failed attempts: 0", so it gives no reason. The topology does, though. For most of the test the whole
Omada home network, with many devices including the computer used day to day, sat behind the probe. Its traffic flowed through the
probe's switch, so in hours when it exceeded 200 kb/s the probe postponed tests as § 32 says. At night the network is almost idle
and the probe measures every hour. The last day fits this: once the probe moved to a switch inside the Omada network and nothing
flowed through it any more, it measured all 11 hours, including the evening hours 21–23, where on working days about one test in three
was usually missing. It is only one, mostly night-time day, though, so it is strong circumstantial evidence rather than proof.

So this one test shows both sides of the mechanism. Traffic from the network behind the probe blocked tests (grey blocks in the
calendar), while the laptop's traffic next to the probe lowered a result (568 Mb/s) because the probe could not see it. The protection
works exactly as the terms describe: it guards against traffic that passes through the probe, and only against that.

### How to check it with the next probe

With the next loan this can be settled with a few simple trials. Start the load a few minutes before the test slot and keep it
running for at least a quarter of an hour.

| Trial | How | What the result means |
|---|---|---|
| Many connections next to the probe | Laptop at the router: `iperf3 -c <public server in Poland> -R -P 16 -t 900`, or a multi-connection downloader | The probe gets clearly less, e.g. half: plain TCP sharing. The probe still gets almost full speed: priority (QoS) somewhere on the path. |
| The same the other way | `iperf3 ... -P 16` without `-R` during the upload test | The same for upload. It also shows how a saturated upload slows the download. |
| Traffic through a probe LAN port | Laptop in a probe LAN port, same load | According to § 32 the test should be postponed: no test in that hour, rather than a lower result. The calendar from this test already points that way. |
| Traffic over the router's Wi-Fi | Laptop on the router's Wi-Fi, close to the probe | No test: the probe hears Wi-Fi. Lower result: it does not. |

Each trial lowers or removes the certified result for that hour, so it is better to run them when the report is not needed for a
complaint. Read the test slot from the panel (UTC, previous day's data), because a new probe may follow a different schedule than
the :12 and :13 of this test. On a 940/940 line the probe will show about 941 Mb/s at most anyway (section 8), so a drop will be
visible, but any operator headroom will not.

### What follows

- **Manipulation only works downwards.** Traffic next to the probe can lower a result, not raise it. The risk is therefore a dishonest
  subscriber who wants to "prove" poor service, not the operator.
- **Single dips change little.** The "normally available" speed is the value reached 80% of the time. Two lowered tests out of 552 did
  not move it at all. Influencing the report would take heavy multi-connection load during most test hours, in a way the probe
  cannot see.
- **An installation that follows the terms does not protect against this by design.** § 30 only requires connecting the probe to a free
  LAN port of the operator's router with DHCP (Figure 1 in the terms is a generic router panel). It does not require the home network
  to sit behind the probe. Devices on the router's other ports and on its Wi-Fi are then out of reach of the probe's counters.
  In this test the Omada network sat behind the probe, but the router's Wi-Fi did not.
- **A network behind the probe shifts tests to the night.** On working days the probe measured 95% of night hours (0–7) but only
  66% of hours between 9:00 and 23:00. The report then leans on the night more than on the evening peak, when lines tend to be
  busiest. Over 30 days this is no problem, but with the minimum period of two days (§ 1) the result could come almost entirely
  from the night.
- **The report does not show it.** Annex 1 lists the result files, but none of them holds foreign traffic, although the 2022 tender
  specification listed "the amount of background traffic" among the factors the system should take into account and identify as far as possible (OPZ, WMP-7 item 9).
- **The reverse risk is theoretical but well known.** According to the OPZ, SMJI test servers were to be placed at internet exchange points (EPIX, Equinix, Thinx, TPIX).
  An operator wanting to look better could prioritise traffic to those addresses. This is a general weakness of any system with publicly
  known test servers. Nothing in this test points to it, and the first trial in the table above would check it.

## 7. How much traffic and power the probe uses

<img src="docs/smji/zrzuty/omada-sonda-1h34m.png" width="300" alt="Omada: probe after 1 h 34 min"> <img src="docs/smji/zrzuty/omada-sonda-10h.png" width="300" alt="Omada: probe after 10 h">

For the last day of the test (from 8 Sep, about 20:40) the probe was plugged into a TP-Link switch managed by an Omada controller,
precisely to see how much data it uses. Nothing else flowed through it then, so the port counters are the probe's own traffic only.
During that time it measured every hour without gaps.
Omada shows the probe's traffic counters on the switch port (MAC and port blurred). The Polish UI shows uptime in hours
("1g 34m" = 1 h 34 min, "10g" = 10 h):

| Reading (Polish time) | Connected for | Down (to the probe) | Up (from the probe) |
|---|---|---:|---:|
| 8 Sep, 22:15 | 1 h 34 min | 3.92 GB | 2.29 GB |
| 9 Sep, 06:41 | 10 h 0 min | 9.77 GB | 6.37 GB |
| **difference (8 h 26 min, 8 test cycles)** | | **5.85 GB** | **4.08 GB** |

At night one hourly cycle averages about **0.73 GB down and 0.51 GB up**. At ~620 Mb/s that is about 9–10 s at full download speed
and 6–7 s of upload. The 2022 tender specification required a test of at least 15 s in each direction (OPZ, WMP-6 item 8), but the contract
was later awarded without a tender (section 9). Besides, it is unclear whether Omada counts GB or GiB, and switch counters are not
a measuring instrument. Traffic was higher in the evening (3.92 GB in the first 1.5 h, i.e. two cycles), probably because of other
tests from the SamKnows catalogue (video, [CDN](GLOSSARY.en.md#cdn), games, section 11).

Over a month this is **on the order of 1 TB** on a 600/600 line (from ~0.9 TB at the night-time rate to ~1.2 TB at the rate over the full 10 h).
A 940/940 line would use proportionally more. Fibre plans usually have no data caps, but it is worth knowing.

| | |
|---|---|
| <img src="docs/smji/img/09-power-idle.jpg" width="260" alt="Power draw 4.6 W"> | <img src="docs/smji/img/10-power-running.jpg" width="260" alt="Power draw 3.8 W"> |
| Power meter: 4.6 W | 3.8 W with the probe running |

The power meter in the photos shows **3.8–4.6 W** (the power supply is rated at 24 W, so it runs far below its limit). Over 30 days that is
about 3 kWh, a few złoty of electricity.

## 8. The 1 Gb/s limit

The limit comes from three places at once:

1. **The terms** (§ 13 and § 37): "the maximum line capacity for which measurements can be made [...] is 1 Gb/s".
   § 38 only allows a wired subscriber network using 10Base-T to 1000Base-T.
2. **The tender specification** (2022 OPZ, WMP-4): "measuring data transfer speed up to 1 Gb/s in both directions".
3. **The hardware:** every Whitebox 8+ port is 1 GbE.

How much actually fits through a 1 GbE port? An Ethernet frame carrying a 1500 B packet takes 1538 B on the wire (preamble, header,
checksum and inter-frame gap), and it carries 1448 B of TCP payload ([IPv4](GLOSSARY.en.md#ip) with TCP timestamps).
1000 Mb/s × 1448/1538 ≈ **941 Mb/s**, or about 929 Mb/s over IPv6. It is like motorway toll gates: a lane can take 1000 cars per hour,
but the gaps between the cars take up room too.

In practice:

- **A 940/940 line** (the author's current contract) is probably not by accident exactly the limit of gigabit Ethernet.
  The probe will measure at most about 941 Mb/s. The result will say "the line is at least as fast as the probe's port",
  but will not show the headroom the operator gives on the 600/600 line (+3.8% and +6.2%).
  On top of that, the dual-core 880 MHz MIPS handles all the test's TCP connections itself, so at ~940 Mb/s it probably runs close
  to its limits. Any slowdown on the probe's side immediately pushes the result below the contract value.
- **Lines of 2 Gb/s and faster** (increasingly common on [XGS-PON](GLOSSARY.en.md#pon)) cannot be verified by SMJI in its current form.
- **Hardware for faster lines already exists.** The Whitebox 9+ in this repository (branch `skwb9p`) has a 2.5 GbE WAN port (RTL8221 [PHY](GLOSSARY.en.md#phy)),
  although its LAN switch connects to the CPU over a 1 Gb/s link ([ANALYSIS.en.md, section 5](ANALYSIS.en.md#5-how-the-whitebox-detects-household-traffic)).
  As of December 2026 the UKE terms still say 1 Gb/s and nothing suggests the probes will be replaced. If a different device arrives
  with the next loan, the WB9+ is the most likely candidate, but that is only a guess.

## 9. Costs, uptake and opinions

### Timeline

| Date | Event | Source |
|---|---|---|
| 1 Dec 2018 | UKE launches the certified PRO Speed Test mechanism (desktop app run by V-SPEED). After a year: over 32,000 registered users, 440,000 tests, almost 30,000 of them certified. | [UKE](https://uke.gov.pl/akt/certyfikowany-mechanizm-monitorowania-internetu,274.html) |
| 8 Apr 2022 | UKE receives nearly PLN 16 million from the EU (POPC, measure 2.1) for its own system. Plan: 17 network probes and 4,000 consumer probes, finished by June 2023. | [TELKO.in](https://www.telko.in/uke-otrzyma-16-mln-zl-na-wlasny-system-monitorowania-jakos-ci-internetu) |
| 2 Sep 2022 | Tender specification (OPZ): 4,000 consumer probes, 17 network probes, measurements up to 1 Gb/s, tests of at least 15 s | [BIP UKE](https://bip.uke.gov.pl/download/gfx/bip/pl/defaultaktualnosci/208/53/1/opz_smji.pdf) |
| 19 Sep 2023 | Contract with **SamKnows Limited** for **PLN 12,617,775.00 net**, negotiated without prior publication (single source). Justification: the Whitebox is "the only ready-to-use solution" with hardware probes. 60-month licence ("Test Agents", "Measurement Platform", "SamKnows One", "Test Targets"). Cisco had acquired SamKnows a week earlier. | [TED notice (UKE BIP copy)](https://bip.uke.gov.pl/download/gfx/bip/pl/defaultaktualnosci/94/738/2/2023-ojs183-572477-pl.pdf) |
| 29 Dec 2023 | UKE publishes the Whitebox 8+ ordering guide and the "public register" of results | [UKE](https://uke.gov.pl/system-monitorowania-jakosci-internetu/rotator-smji/instrukcja-zamawiania-whitebox-8,2.html), [BIP](https://bip.uke.gov.pl/smji/) |
| 6 Aug 2024 | UKE estimates the cost of a support service for shipping probes. Plan: 2,000 probes by the end of 2024 and 18,000 by the end of 2025, 20,000 in total. | [BIP UKE](https://bip.uke.gov.pl/szacowanie-wartosci-zamowienia-/zaproszenie-do-ustalenia-szacunkowej-wartosci-zamowienia-ba-wzp-26-6-47-2024,222.html), [TELKO.in](https://www.telko.in/uke-chce-rozeslac-20-tys-probnikow-do-pomiarow-jakosci-sieci-uzytkownikom-internetu) |
| 31 Oct 2024 | Certified PRO Speed Test ends (a month before the certificate expired). Since 2018: 356,000 certified and over 3.2 million uncertified tests. | [Telepolis](https://www.telepolis.pl/wiadomosci/speed-test-juz-nie-bedzie-mierzyl-internetu-dla-uke) |
| 25 Jul 2025 | SMJI certificate. According to the available sources, Poland had no certified measurement mechanism for almost 9 months. | [`certyfikat_smji.pdf`](docs/smji/dokumenty/certyfikat_smji.pdf), [UKE](https://uke.gov.pl/en/newsroom/the-president-of-uke-signed-the-smji-certificate,411.html) |
| 25 Jul – 31 Dec 2025 | **51 kits** for private individuals, **4,581** for NASK (tests in OSE schools), 12 for the National Institute of Telecommunications. Download below 80% of the declared value in 4 cases, upload in 8. | [TELKO.in](https://www.telko.in/zapedy-uke-do-budowy-systemu-do-monitoringu-internetu-kosztowne-dla-podatnikow), [GSMONLINE](https://www.gsmonline.pl/artykuly/uke-wydal-16-mln-zl-z-unii-z-systemu-skorzystalo-51-internautow) |
| 22 Dec 2025 – 20 Apr 2026 | The [Ombudsman](GLOSSARY.en.md#rpo) asks why applications can only be filed electronically. UKE replies that POPC requires it (project durability until 7 May 2029) and, from 14 Apr 2026, allows paper applications in exceptional cases. | [Ombudsman](https://bip.brpo.gov.pl/sites/default/files/2026-01/Do_UKE__internet_jakosc_uslug_22_12_2025.pdf), [UKE 13 Jan](https://bip.brpo.gov.pl/sites/default/files/2026-01/Odpowiedz_UKE_internet_jakosc_uslug_13_01_2026.pdf), [UKE 20 Apr](https://bip.brpo.gov.pl/sites/default/files/2026-04/Odpowiedz_UKE_internet_jakosc_uslug_20_04_2026.pdf) |
| 4–12 May 2026 | Critical articles in the trade press (below) | |

### Money

- **Project value:** PLN 20,950,906.19, of which PLN 17,730,751.90 (84.63%) from the EU and the rest from the state budget,
  delivered in 2022–2023 ([UKE](https://uke.gov.pl/system-monitorowania-jakosci-internetu/)).
- **Largest item:** the PLN 12.6 million (net) contract with SamKnows (probes, 5-year licences, deployment).
- **For scale:** PLN 20.95 million divided by the 4,644 kits handed out in 2025 is about PLN 4,500 per kit. Critics count
  only the 51 private individuals, because they were the e-service's main audience. Both figures ignore running costs
  and the fact that the probes can keep circulating until 2029.

### Opinions

- **ISPortal, "UKE's new measurement system – the blunder of the decade?"** (12 May 2026): 51 kits is "embarrassingly low" against
  about 3 million tests on SpeedTest.pl in April 2025 alone. Complaints: a "bureaucratic loop" (to prove the internet does not work you need
  working internet to get through the PUE procedure), little value for intermittent problems, no published indicators (cost per test, time from
  application to report). The author also asks about the supply chain: FCC documentation names manufacturers in China
  (Taicang T&W Electronics and Shenzhen Gongjin Electronics), while stressing that the article does not claim, without evidence,
  that they are high-risk vendors ([ISPortal](https://isportal.pl/wtopa-dekady/)).
- **TELKO.in** (4 May 2026): the tool is not "user friendly", and the school measurements serve as UKE's "alibi". The author asks
  whether this was "burning EU funds" ([TELKO.in](https://www.telko.in/zapedy-uke-do-budowy-systemu-do-monitoringu-internetu-kosztowne-dla-podatnikow)).
- **TELKO.in, a telecom operator's opinion** (6 May 2026): unclear instructions, the probe does not tell you whether it is connected
  correctly (on error, results simply do not appear), and on [FTTH](GLOSSARY.en.md#ftth) networks problems usually lie in the home network
  (Wi-Fi, router placement), which the probe does not examine ([TELKO.in](https://www.telko.in/system-monitorowania-jakosci-internetu-uke-na-cenzurze-to-zadna-pomoc-dla-uzytkownika-internetu)).
- **UKE's arguments:** a certified measurement within the meaning of Article 4(4) of EU Regulation 2015/2120 (grounds for a complaint
  and a court case), free, automatic and independent of the user's computer (load, Wi-Fi, background apps).
  The contract notice stresses that the user only has to authenticate and plug in the probe.
- **From this test's perspective:** the process worked from application to report, and the report arrived one day after the
  measurements ended. Two points from the press were confirmed, though. The panel does not say why there are fewer tests,
  and the probe does not see traffic that bypasses it (section 6).

## 10. How to order a probe

As of December 2026, according to the UKE guide and the terms (copies in [`docs/smji/dokumenty/`](docs/smji/dokumenty/)):

1. **PUE account.** Go to [pue.uke.gov.pl](https://pue.uke.gov.pl) (UKE's e-services platform), create an account and fill in
   "Twoje konto" (your account).
2. **Application.** Find the form "Wniosek o udostępnienie próbnika konsumenckiego w celu dokonania pomiaru jakości usługi dostępu
   do sieci Internet" (Consumer → SMJI tab). Enter the service address, shipping address, operator, contract speeds and medium.
   Tick the consents and sign with a Trusted Profile ([Profil Zaufany](GLOSSARY.en.md#profil-zaufany)) or a qualified or personal signature, then send it.
   Guide with screenshots: [`jak_zamowic_urzadzenie_pomiarowe...pdf`](docs/smji/dokumenty/jak_zamowic_urzadzenie_pomiarowe_do_weryfikacji_jakosci_uslug_dostepu_do_internetu.pdf).
3. **Without a Trusted Profile.** Since 14 Apr 2026, in exceptional cases a paper application is possible
   ([`zalacznik_nr_2_do_regulaminu_uslugi_smji.pdf`](docs/smji/dokumenty/zalacznik_nr_2_do_regulaminu_uslugi_smji.pdf)),
   handed in in person at UKE's head office in Warsaw (ul. Giełdowa 7/9), where an employee checks your ID (§ 14(2) of the terms of 14 Apr 2026).
4. **Shipping.** UKE sends the kit at its own cost: probe, power supply, [RJ-45](GLOSSARY.en.md#rj45) cable, instructions and a return label (§ 15–16).
   In this test the confirmation came by email from UKE, and the probe was delivered by a courier who arranges the delivery first.
   The same email carried the terms and the privacy notice (identical to the copies in this repository, same [SHA-256](GLOSSARY.en.md#hash)), the installation
   guide ([`instrukcja_instalacji_whitebox_8plus.pdf`](docs/smji/dokumenty/instrukcja_instalacji_whitebox_8plus.pdf))
   and the return instructions. Technical questions can go to smji@uke.gov.pl.
   One person can order one kit (§ 17). When probes run short, first-time applicants go first, then those who have gone longest without a measurement (§ 19).
5. **Connection.** A free LAN port on the operator's router with DHCP enabled, and a 230 V socket (§ 30). Fixed lines only,
   up to 1 Gb/s, over a wired Ethernet network (§ 37–39).
6. **Measurement.** Up to 24 tests per day. The measurement period is at least two days (§ 1); this test ran for 30 days.
   Results are in the [smji.uke.gov.pl](https://smji.uke.gov.pl) panel after entering the ID from the sticker on the probe,
   but only for the previous day.
7. **Return and report.** Send the probe back with the return label. The report appears on PUE only after UKE confirms the probe
   came back intact (§ 25). The terms set no return deadline (§ 11: after the measurement period that ended with a report), but UKE's
   email and return instructions ask for the return 14 days after receiving the parcel.
   In this test the probe ran for about 4 weeks (11 Aug – 9 Sep 2025) and UKE did not ask for an earlier return, while the terms
   require a return after the measurement period or whenever UKE asks (§ 11). So the 14 days look like an organisational request
   rather than a hard limit, but that is an inference from a single case. You book the pickup yourself with the courier
   Global Express (by phone or by email to zlecenia@globalexpress.pl), at UKE's cost. A PUE email "Odebrano dokument" announces the report.
   You have 14 days to collect it: log in to pue.uke.gov.pl, go to Dokumenty → Odebrane and sign the official proof of delivery (UPD)
   with a Trusted Profile or a qualified signature. Only then can you download the report.
8. **What is not allowed.** Lending the probe to others (§ 12), or copying, modifying, decompiling or disassembling its software (§ 29).
   The code in this repository comes from SamKnows' GPL page, not from the device.

Practical tips from the test:

- Times in the panel and the report are UTC. Subtract 2 hours from Polish summer time, 1 hour in winter, before comparing
  a result with your own notes.
- Traffic from devices that bypass the probe lowers the result, and the probe will not notice. If you want clean results,
  do not saturate the line around the top of the hour. If the home network sits behind the probe, it will postpone tests
  more often, but the results will be more honest. In this test, with the home network behind it, the probe measured only 66% of
  hours between 9:00 and 23:00 on working days (section 6).
- A lower "number of tests" in the panel with zero failures means the probe postponed or skipped tests, most likely because of
  traffic it can see (section 6).
- The panel only shows yesterday's results. If you want your own history, save the page every day (that is how the PDFs
  in this repository were made).

## 11. Trivia

- **The probe ID works as a PIN.** The SMJI panel asks for "your probe's ID" and replies "PIN correct. Fetching measurement results."
  The ID is printed on the probe's sticker and on the box. Anyone who knows the ID can see the current borrower's results.
  After the return the panel shows "no measurement data", but the probe goes on to the next person. That is why the ID is blurred
  in every photo and hidden in the PDFs in this repository.
- **The panel only shows the previous day.** Every saved PDF has a measurement date one day earlier than the save date
  (e.g. a page saved on 26 Aug shows 25 Aug), and on 11 Sep, the day after the measurement period ended, the panel had no data.
- **The panel is Streamlit 1.31.1** ("Made with" dialog), and the charts are Plotly. Plotly's default chart export name is `newplot.png`.
  <img src="docs/smji/zrzuty/smji-streamlit.png" width="400" alt="SMJI panel: Made with Streamlit">
- **The "public register" of results is empty.** The only file on [UKE's BIP](https://bip.uke.gov.pl/smji/), `rejestr_smji_29_12_2023.xlsx`,
  holds only two header rows (location, contract data, measurement results). The file downloaded on 16 Dec 2026 is byte-for-byte identical
  to the copy from August 2025 (SHA-256 `c3d529d7…`, [copy](docs/smji/dokumenty/rejestr_smji_29_12_2023.xlsx)).
- **The test catalogue is broad.** Annex 1 to the terms describes over 40 kinds of result files. Besides speed there are latency under load,
  [DNS](GLOSSARY.en.md#dns), web browsing, CDN, video conferencing, social media, YouTube, Netflix and latency to the servers of 23 games
  (from Among Us to World of Warcraft). The file names (`curr_httpgetmt`, `curr_webget`, `curr_dlping`) are SamKnows test names.
  This matches [ANALYSIS.en.md](ANALYSIS.en.md#6-tests-and-measurement-tools-visible-in-the-code): the tests do not live in the firmware
  but arrive in a package from the server.
- **Schools and NASK.** Most probes (4,581) went to schools on the National Educational Network (OSE), which NASK runs.
  The materials include NASK's service quality statement
  ([`jakosc_uslug_nask_pib_od_2024-11-10.pdf`](docs/smji/dokumenty/jakosc_uslug_nask_pib_od_2024-11-10.pdf)).
- **SamKnows is now part of Cisco ThousandEyes.** samknows.com pages redirect to thousandeyes.com, and help for Whitebox owners
  is at docs.volunteers.thousandeyes.com. The UKE contract was signed a week after the Cisco acquisition.
- **The same EU programme on both ends of the cable:** the Fiberhost line and the UKE probe carry the same POPC logos.

## 12. Materials and what was removed

| Directory | Contents |
|---|---|
| [`docs/smji/img/`](docs/smji/img/) | 14 selected photos (out of 25), scaled down to 1600 px. Duplicates (the same shot taken twice) were left out. |
| [`docs/smji/zrzuty/`](docs/smji/zrzuty/) | Windows Task Manager (experiment), Omada (probe counters), charts from the SMJI panel, the Streamlit dialog, three pages of the UKE report with personal data covered |
| [`docs/smji/pomiary/`](docs/smji/pomiary/) | 18 daily summaries from the SMJI panel (PDF), the "no data" page after the return, and `raport-godzinowy-utc.csv` (1,111 results from the UKE report) |
| [`docs/smji/wykresy/`](docs/smji/wykresy/) | SVG charts from this document (PL and EN), generated from the CSV file: hourly results and the test calendar |
| [`docs/smji/dokumenty/`](docs/smji/dokumenty/) | Public UKE documents: terms of 17 Sep 2024 (PDF; the current version of 14 Apr 2026 is on the UKE site only as HTML and adds § 14(2) on paper applications, with the same paragraph numbering) with Annexes 1 and 2 (the paper application form of April 2026), privacy notice, application form, ordering guide, the Whitebox 8+ installation guide from the box (PL/EN, 2 pages), project information, SMJI certificate, the empty register, the POPC margin squeeze test description and NASK's service quality statement |

For privacy:

- **Not published:** the emails from UKE and to the courier (they contain personal data and the case number; only their content is described), the return instructions (a UKE employee's contact details), the UKE cover letter, the full certified measurement report and the signature file (`.xades`).
  The report contains the subscriber's name, the service address, the public IP address and the case number. Taken from it were
  the measurement results (the CSV and the table in section 5) and screenshots of three pages, with those details covered by a solid
  grey box (not pixelation, which cannot be fully trusted for text).
- **Blurred or hidden:** the probe ID (in photos and PDFs, because it works as a PIN), the MAC address, the serial number,
  the probe's IPv6 address (it contains the MAC) and the switch MAC in Omada. The barcode on the box label (it encodes the MAC) and the
  power supply S/N with its barcode are covered by a solid grey box, as is the small bottom label in the close-up photo of the ports.
- **[EXIF](GLOSSARY.en.md#exif) metadata removed**, including the GPS coordinates found in three phone photos.
- The panel PDFs were converted to images (110 dpi), so they no longer contain a text layer with the ID.

## 13. Sources

Provided by the author (Polish):

- ISPortal, "Nowy system pomiarowy UKE – wtopa dekady?" (12 May 2026): https://isportal.pl/wtopa-dekady/
- UKE, Internet Quality Monitoring System: https://uke.gov.pl/system-monitorowania-jakosci-internetu/
- TELKO.in, "UKE chce rozesłać 20 tys. próbników..." (7 Aug 2024): https://www.telko.in/uke-chce-rozeslac-20-tys-probnikow-do-pomiarow-jakosci-sieci-uzytkownikom-internetu
- UKE BIP, invitation BA.WZP.26.6.47.2024 (6 Aug 2024): https://bip.uke.gov.pl/szacowanie-wartosci-zamowienia-/zaproszenie-do-ustalenia-szacunkowej-wartosci-zamowienia-ba-wzp-26-6-47-2024,222.html
- TELKO.in, "Zapędy UKE do budowy systemu do monitoringu internetu kosztowne dla podatników" (4 May 2026): https://www.telko.in/zapedy-uke-do-budowy-systemu-do-monitoringu-internetu-kosztowne-dla-podatnikow
- TELKO.in, "System Monitorowania Jakości Internetu UKE na cenzurze..." (6 May 2026): https://www.telko.in/system-monitorowania-jakosci-internetu-uke-na-cenzurze-to-zadna-pomoc-dla-uzytkownika-internetu
- UKE, "Certyfikowany mechanizm monitorowania internetu" (PRO Speed Test, 18 Dec 2019): https://uke.gov.pl/akt/certyfikowany-mechanizm-monitorowania-internetu,274.html
- TELKO.in, "UKE otrzyma 16 mln zł na własny system monitorowania jakości internetu" (8 Apr 2022): https://www.telko.in/uke-otrzyma-16-mln-zl-na-wlasny-system-monitorowania-jakos-ci-internetu

Additional:

- Contract award notice for SamKnows (TED 2023/S 183-572477, copy on UKE BIP): https://bip.uke.gov.pl/download/gfx/bip/pl/defaultaktualnosci/94/738/2/2023-ojs183-572477-pl.pdf
- SMJI tender specification (OPZ, 2022): https://bip.uke.gov.pl/download/gfx/bip/pl/defaultaktualnosci/208/53/1/opz_smji.pdf
- E-service terms and annexes: https://uke.gov.pl/system-monitorowania-jakosci-internetu/regulamin-e-uslugi
- Whitebox 8+ ordering guide: https://uke.gov.pl/system-monitorowania-jakosci-internetu/rotator-smji/instrukcja-zamawiania-whitebox-8,2.html
- SMJI public register (BIP): https://bip.uke.gov.pl/smji/
- UKE, SMJI certificate: https://uke.gov.pl/en/newsroom/the-president-of-uke-signed-the-smji-certificate,411.html
- Telepolis, end of PRO Speed Test certification (31 Oct 2024): https://www.telepolis.pl/wiadomosci/speed-test-juz-nie-bedzie-mierzyl-internetu-dla-uke
- GSMONLINE, "UKE wydał 16 mln zł z Unii – z systemu skorzystało 51 internautów" (4 May 2026): https://www.gsmonline.pl/artykuly/uke-wydal-16-mln-zl-z-unii-z-systemu-skorzystalo-51-internautow
- Ombudsman and UKE correspondence on paper applications: https://bip.brpo.gov.pl/sites/default/files/2026-01/Do_UKE__internet_jakosc_uslug_22_12_2025.pdf, https://bip.brpo.gov.pl/sites/default/files/2026-01/Odpowiedz_UKE_internet_jakosc_uslug_13_01_2026.pdf, https://bip.brpo.gov.pl/sites/default/files/2026-04/Odpowiedz_UKE_internet_jakosc_uslug_20_04_2026.pdf
- ThousandEyes, "Test interruption: cross traffic": https://docs.volunteers.thousandeyes.com/help-center/your-whitebox/test-interruption-cross-traffic
- SamKnows, "What to do if your Whitebox isn't collecting data: Cross traffic": https://samknows.zendesk.com/hc/en-gb/articles/360001852117-What-to-do-if-your-Whitebox-isn-t-collecting-data-Cross-traffic
- ThousandEyes, "Whitebox Model Specs": https://docs.volunteers.thousandeyes.com/help-center/your-whitebox/whitebox-model-specs
- UKE, current e-service terms of 14 Apr 2026 (HTML): https://uke.gov.pl/system-monitorowania-jakosci-internetu/regulamin-e-uslugi
- SamKnows, "Same Whitebox, new antennas" (now redirects to ThousandEyes): https://samknows.com/blog/whitebox-8-plus
- TechInfoDepot, SamKnows SK-WB8: https://techinfodepot.shoutwiki.com/wiki/SamKnows_SK-WB8
- fcc.report, FCC ID 2AGPP-SK-WB8V2: https://fcc.report/FCC-ID/2AGPP-SK-WB8V2
- maclookup.app, prefix 24:0B:88: https://maclookup.app/macaddress/240b88
- Gongjin Electronics (T&W), group structure: https://twsz.com/en/about/layout.html
