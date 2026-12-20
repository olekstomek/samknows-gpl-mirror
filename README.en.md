# SamKnows GPL mirror

**Wersja polska:** [README.md](README.md)

A mirror of the files SamKnows publishes under the GPL at
<https://files.samknows.com/~gpl/> (downloaded on 2026-12-16).
SamKnows supplies measurement devices (Whiteboxes), among others for the
Internet Quality Monitoring System (SMJI) of UKE, the Polish telecoms regulator.

Technical analysis (how the probe works, the role of OpenWrt, changes compared with upstream): [ANALYSIS.en.md](ANALYSIS.en.md) (EN), [ANALYSIS.md](ANALYSIS.md) (PL).

The UKE probe in practice (a 30-day test of a Whitebox 8+, an attempt to manipulate a measurement, the 1 Gb/s limit, costs, opinions and how to order a probe):
[SMJI.en.md](SMJI.en.md) (EN), [SMJI.md](SMJI.md) (PL).

Glossary (NAT, UPnP, TLS, RTC, OLT/ONT, GPL and more, by category, with analogies): [GLOSSARY.en.md](GLOSSARY.en.md) (EN), [GLOSSARY.md](GLOSSARY.md) (PL).

> The write-ups and analysis in this repository may contain mistakes. Comments and corrections are welcome,
> see [Feedback and corrections](#feedback-and-corrections).

The repository has two layers:

1. **The `main` branch**: each archive unpacked into its own directory, convenient for browsing.
2. **History branches**: the real git history (where the archive had one) or
   a snapshot attached to the upstream OpenWrt history, so that the diff shows what SamKnows changed.

## Contents of `main`

| Directory | Source archive | File date | What it is | History branch |
|---|---|---|---|---|
| `openwrt_wr741nd_20110501/` | `openwrt_wr741nd_20110501.tar.gz` | 2011-11-03 | OpenWrt for the TP-Link TL-WR741ND (SVN trunk r26878 working copy) | `wr741nd`, `feeds/wr741nd/packages` |
| `openwrt_wr1043nd_20110501/` | `openwrt_wr1043nd_20110501.tar.gz` | 2011-11-03 | OpenWrt for the TP-Link TL-WR1043ND (SVN trunk r26878) | `wr1043nd`, `feeds/wr1043nd/packages` |
| `openwrt_wr741ndv4_20130502/` | `openwrt_wr741ndv4_20130502.tar.gz` | 2013-05-02 | OpenWrt for the TL-WR741ND v4 (SVN trunk r31467) | `wr741ndv4`, `feeds/wr741ndv4/packages` |
| `openwrt_wdr3600_20131104/` | `openwrt_wdr3600_20131104.tar.gz` | 2013-11-04 | OpenWrt Attitude Adjustment for the TL-WDR3600 (SVN branches/attitude_adjustment r35673) | `wdr3600`, `feeds/wdr3600/packages` |
| `openwrt_skwb8_gpl/` | `openwrt_skwb8_gpl.tar.xz` | 2017-03-21 | OpenWrt Chaos Calmer for the SamKnows Whitebox 8 (git repository) | `skwb8/samknows_firmware1`, `openwrt_packages/*` |
| `skwb8_uboot/` | `skwb8_uboot.tar.gz` | 2016-10-25 | U-Boot for the Whitebox 8 | `skwb8_uboot` |
| `skwb8_v5/` | `skwb8_v5.tar.gz` | 2023-09-05 | LEDE 17.01 for the Whitebox 8, version 5 | `skwb8_v5`, `lede_packages/skwb8_v5` |
| `skwb9p/` | `skwb9p.tar.gz` | 2023-06-30 | OpenWrt for the Whitebox 9+ | `skwb9p`, `lede_packages/skwb9p` |
| `skwb9p_v2/` | `skwb9p_v2.tar.gz` | 2023-09-05 | OpenWrt for the Whitebox 9+, version 2 | `skwb9p` (second commit) |
| `sip_client/`, `sip_server/` | `sip_client.tar.gz`, `sip_server.tar.gz` | 2023-03-30 | Client and server for the SIP/RTP test | `sip/pjsip-siprtp` |
| `gpl_linked_tests_20111101/` | `gpl_linked_tests_20111101.tar.gz` | 2011-11-03 | Tests linked against GPL libraries | (`main` only) |
| `docs/` | `GNU_License.pdf`, `SamKnowsRouterAgent-v61-1728898889.pdf` | | PDF documents | |
| `docs/gpl-source-page/` | (not from the archives) | 2026-12-16 | The state of the source page on the download date, described [below](#source-page-as-of-2026-12-16) | |
| `docs/smji/` | (not from the SamKnows server) | 2025 | Materials from the UKE probe test described in [SMJI.en.md](SMJI.en.md): photos, results, screenshots, public UKE documents | |

Each directory holds the archive's contents without its single top-level directory
(e.g. `attitude_adjustment/` in `openwrt_wdr3600_20131104.tar.gz`).

### What was left out of git

To keep the repository easy to browse, the directories do **not** contain:

- `dl/` (source tarballs downloaded by the build system, e.g. the kernel and GCC, up to ~310 MB per archive),
- `bin/`, `build_dir/`, `staging_dir/`, `tmp/` (build output and temporary files),
- `.svn/` and `.git/` metadata (the git history is in the branches below).

The complete original archives are at <https://files.samknows.com/~gpl/> ([page snapshot](#source-page-as-of-2026-12-16)),
and their checksums from the download date are in [`SHA256SUMS`](SHA256SUMS).
A copy of the same 14 files (unchanged, checksums match) is in the [`gpl-archives-2026-12-16`](https://github.com/olekstomek/samknows-gpl-mirror/releases/tag/gpl-archives-2026-12-16) release,
in case the SamKnows server goes offline.

## Source page (as of 2026-12-16)

All the code comes from the public directory <https://files.samknows.com/~gpl/>. It is a plain Apache directory listing
with the Apaxy theme: 14 files, no descriptions. The page may disappear one day. According to the `GNU_License.pdf` notice,
SamKnows provides the sources for three years after the last Whitebox shipment, and the company itself has been part of Cisco
since 2023, so the samknows.com domain already redirects to thousandeyes.com. That is why the state of the page on the download
date was saved:

<img src="docs/gpl-source-page/files-samknows-gpl-2026-12-16.png" width="780" alt="Listing of files.samknows.com/~gpl/ on 2026-12-16">

- [`files-samknows-gpl-2026-12-16.png`](docs/gpl-source-page/files-samknows-gpl-2026-12-16.png): a screenshot of the page.
  The dates in the "Last modified" column are in UTC.
- [`index-2026-12-16.html`](docs/gpl-source-page/index-2026-12-16.html): an HTML copy of the listing fetched the same day
  (without the stylesheet and icons).
- [`files-2026-12-16.tsv`](docs/gpl-source-page/files-2026-12-16.tsv): every file with its exact size in bytes, the server's
  `Last-Modified` header and its SHA-256 sum (the same sums as in [`SHA256SUMS`](SHA256SUMS)).
- The Internet Archive also has an independent copy of the page, e.g. from 2026-04-15: [web.archive.org](https://web.archive.org/web/20260415110216/https://files.samknows.com/~gpl/).

## History branches

Every snapshot that has a public source is attached to the exact upstream commit.
The last commit of a branch (or the last two, if there is a separate commit with `feeds/`) therefore shows in its diff
exactly what SamKnows changed. The bases were found by comparing file trees with upstream commits
and picking the commit with the fewest differences.

### Firmware

| Branch | Upstream base | What it contains |
|---|---|---|
| `wr741nd`, `wr1043nd` | OpenWrt trunk SVN r26878 (`0da640d`) | the upstream commit, then `feeds/`, then the SamKnows changes |
| `wr741ndv4` | OpenWrt trunk SVN r31467 (`4ef95be`) | as above |
| `wdr3600` | OpenWrt 12.09 Attitude Adjustment SVN r35631 (`1f7d9b7`), working copy r35673 | as above |
| `skwb8/samknows_firmware1` | OpenWrt 15.05 Chaos Calmer `04d677e` | the original git history from `openwrt_skwb8_gpl` (34 SamKnows commits, 2015–2016). The archive held a shallow copy; its base `9d45714` (an SVN import with the same tree as `04d677e`) is kept as a separate commit with an empty diff and attached to upstream `04d677e`, so the SamKnows commit hashes differ from the original ones, while the content, authors and dates are the same. |
| `skwb8_v5` | LEDE 17.01 `66b071f` (`v17.01.2-48`, 2017-08-01) | the upstream commit, then `feeds/`, then the SamKnows changes |
| `skwb9p` | OpenWrt main `c3322cf` (2022-11-02) | the upstream commit, then `feeds/`, then `skwb9p`, and finally `skwb9p_v2` |

The upstream history comes from [openwrt/openwrt](https://github.com/openwrt/openwrt) and [openwrt/archive](https://github.com/openwrt/archive)
(same commit hashes).

### Package feeds

| Branch | Upstream base | Notes |
|---|---|---|
| `feeds/wr741nd/packages` | OpenWrt packages SVN r26863 (`150cffa`) | the only differences are line endings (CRLF) in 6 patch files |
| `feeds/wr1043nd/packages` | OpenWrt packages SVN r26800 (`380595b`), working copy r26806 | as above |
| `feeds/wr741ndv4/packages` | OpenWrt packages SVN r31254 (`35b9f92`), working copy r31273 | line endings in 8 files |
| `feeds/wdr3600/packages` | OpenWrt packages_12.09 SVN r35529 (`2363121`), working copy r35673 | line endings and one SamKnows change: `libs/curl/Makefile` gets `--with-ca-path=/etc/ssl/certs/` |
| `openwrt_packages/master`, `openwrt_packages/for-15.05`, `openwrt_packages/samknows_wb8` | fork of openwrt/packages (original hashes) | the nested `feeds/packages` repository from `openwrt_skwb8_gpl`, checked out on `samknows_wb8` |
| `lede_packages/skwb8_v5` | [SamKnows/lede_packages](https://github.com/SamKnows/lede_packages) `68a506d` (branch `skwb8_v2`) | the commit pinned in `feeds.conf` of the `skwb8_v5` archive; the `feeds/packages` contents of the archive are identical to it |
| `lede_packages/skwb9p` | SamKnows/lede_packages `5910cc8` (branch `skwb9p`) | as above, for `skwb9p` and `skwb9p_v2` |

Source of the SVN package history: `https://git.openwrt.org/openwrt/svn-archive/packages.git`.

Without separate branches:

- `feeds/luci` (2011–2013) is identical to the `contrib/package` directory in [openwrt/luci](https://github.com/openwrt/luci)
  from that period (e.g. `0f17de5` for `wr741nd`). The only difference is the expanded SVN `$Id$` keyword.
  The LuCI git history has no SVN revision numbers, and the feed is only a subdirectory of the repository, so there is no meaningful base to attach to.
- `feeds/xwrt` (X-Wrt from `x-wrt.googlecode.com`) has no public git source.
- The `samknows` feed (`openwrt_skwb8_gpl/feeds/samknows`) comes from a private SamKnows repository.

### Other

| Branch | Upstream base | Notes |
|---|---|---|
| `skwb8_uboot` | U-Boot `U-Boot-1_1_3` (`2893ecb`, 2005) from [u-boot/u-boot](https://github.com/u-boot/u-boot) | the diff covers the changes from the Ralink/MediaTek SDK (the `rt2880` board, MT7621) and the removal of other boards |
| `sip/pjsip-siprtp` | `pjsip-apps/src/samples/siprtp.c` from pjproject SVN r5035 ([`b20d77c`](https://github.com/pjsip/pjproject/blob/b20d77c49ff72195233dc3ba797e4117f3e777b4/pjsip-apps/src/samples/siprtp.c)) | the first commit is synthetic: the pjproject sample file copied to the places of `siprtpjitter_client.c` and `siprtpjitter_server.c` (both SamKnows files carry the header `$Id: siprtp.c 5035`). The second commit is the SamKnows code. |

`gpl_linked_tests` (webget, pcap) has no known upstream source.

Snapshot commits carry the date of the archive file on the server.
The archives contained no `.gitmodules` file and no submodules.

## SamKnows code on GitHub

SamKnows (part of Cisco ThousandEyes since 2023) also publishes part of this code in the
[github.com/SamKnows](https://github.com/SamKnows) organization. This mirror does not replace those repositories, it fills the gaps.
Comparison as of 2026-12-16:

| On `main` | Counterpart on SamKnows' GitHub | Only here |
|---|---|---|
| `skwb8_v5/` | [SamKnows/lede_source](https://github.com/SamKnows/lede_source), branch `skwb8_v5`, commit `a9d0166` (2023-08-29) | nothing: the archive is that commit without `Jenkinsfile` and `jenkins/` |
| `skwb9p/` | SamKnows/lede_source, branch `skwb9p`, commit `82ebc5f` (2023-04-17); the branch has since moved to `da406a5` (2023-07-17, U-Boot `pstore` patch) | nothing, as above |
| `skwb9p_v2/` | SamKnows/lede_source, branch `skwb9p_v2`, commit `b8b0bab` (2023-08-29) | nothing, as above |
| `feeds/packages` in `skwb8_v5/`, `skwb9p/` | [SamKnows/lede_packages](https://github.com/SamKnows/lede_packages) (the `lede_packages/*` branches below) | nothing |
| `openwrt_skwb8_gpl/` (WB8, Chaos Calmer) | none; according to `feeds.conf` their package fork lived on Bitbucket | the history of 34 SamKnows commits and the `openwrt_packages` fork |
| `openwrt_wr741nd_*`, `openwrt_wr1043nd_*`, `openwrt_wr741ndv4_*`, `openwrt_wdr3600_*` | none | everything |
| `skwb8_uboot/`, `sip_client/`, `sip_server/`, `gpl_linked_tests_20111101/` | none | everything |

The `samknows` feed (`git@github.com:SamKnows/skopenwrt_packages.git` in `feeds.conf`) is private in both sources.

On this mirror's `skwb8_v5` and `skwb9p` branches the SamKnows changes are a single commit. The full history from the same upstream
base (`66b071f` and `c3322cf`) is in SamKnows/lede_source: 58 commits for `skwb8_v5` and 71 for `skwb9p`. The fact that SamKnows
started from the same commits confirms the bases chosen in this mirror. lede_source also holds versions that are not in the GPL
archives, e.g. `skwb8_v2`–`skwb8_v4`, `skwb8_recovery_v1` and `v4`–`v6` and `skwb9p_installer`, and branches for other devices (Turris Omnia, Linksys MX5600).

In case that repository disappears, all of its `skwb*` branches (Whitebox 8 and 9+) were copied here unchanged,
with the original hashes, authors and dates, as `lede_source/<name>` (as of 2026-12-16):

| Branch here | Last commit | Date |
|---|---|---|
| `lede_source/skwb8_recovery_v1` | `c582a91` | 2017-06-07 |
| `lede_source/skwb8_recovery_v4` | `c1b4a0e` | 2021-02-15 |
| `lede_source/skwb8_recovery_v5` | `646ee44` | 2021-06-17 |
| `lede_source/skwb8_recovery_v6` | `2fce1de` | 2023-08-29 |
| `lede_source/skwb8_v2` | `8f7a64f` | 2015-11-10 |
| `lede_source/skwb8_v3` | `9e0c947` | 2020-11-04 |
| `lede_source/skwb8_v4` | `6f98af5` | 2021-02-11 |
| `lede_source/skwb8_v5` | `a9d0166` | 2023-08-29 |
| `lede_source/skwb9p` | `da406a5` | 2023-07-17 |
| `lede_source/skwb9p_installer` | `f4f65bd` | 2023-04-21 |
| `lede_source/skwb9p_installer_v2` | `3bf5f76` | 2023-09-01 |
| `lede_source/skwb9p_v2` | `b8b0bab` | 2023-08-29 |
| `lede_source/skwb9pv2test` | `45c6529` | 2023-05-17 |

## Related projects (trivia)

- [sabyahsan/Youtube-test](https://github.com/sabyahsan/Youtube-test): an academic YouTube quality test in C
  (libcurl + ffmpeg, MIT license), written to run on SamKnows probes for large-scale measurements.
  It measures stalls, start-up delay and throughput, among others, and only demuxes the audio and video without decoding them.
  It is described in: Ahsan, Bajpai, Ott, Schönwälder, ["Measuring YouTube from dual-stacked hosts"](https://doi.org/10.1007/978-3-319-15509-8_19),
  PAM 2015. A separate `Makefile_wrt` builds it for OpenWrt through an external `sk-probe/build_system/Makefile` (most likely the SamKnows probe build system, not in the repository)
  and has CPU settings for, among others, `wr741nd`, `wr741ndv4`, `wr1043nd` and `wdr3600`, the same routers as the archives in this mirror.
  **It is not part of the SamKnows GPL code or the firmware** in this mirror and is no longer maintained (last commit in 2019).
  It builds its own ffmpeg 2.2.3 with the MOV, Matroska and FLV demuxers, so it does not use the "Adapt ffmpeg to our needs" patch
  in the `openwrt_packages` fork (WB8, 2015), which adds FLV and HLS demuxers ([ANALYSIS.en.md](ANALYSIS.en.md)); they share only the topic.
  SamKnows' tests, video included, live in the package downloaded from the server, whose code is not public.

## Feedback and corrections

The code analysis ([ANALYSIS.en.md](ANALYSIS.en.md)) and the probe test write-up ([SMJI.en.md](SMJI.en.md)) are based on a
review of the code, documents and a single test. They may contain mistakes, inaccuracies or outdated information,
and some conclusions are inferences (marked with the word "probably"). If something is wrong, missing, or you know a better source:

- report it in the [issues](https://github.com/olekstomek/samknows-gpl-mirror/issues), ideally with a link to the file, commit or source,
- or open a [pull request](https://github.com/olekstomek/samknows-gpl-mirror/pulls) with a fix.

Input from people who have tested a UKE probe or know the SamKnows software from the inside is welcome too.

## License

The code comes from SamKnows and upstream projects (OpenWrt, LEDE, U-Boot and others)
and is covered by the licenses stated in the individual directories, mainly GPL-2.0.

This mirror is not affiliated with SamKnows, Cisco or UKE. Product names and trademarks belong to their owners.
The write-ups (README, ANALYSIS, SMJI, GLOSSARY), photos and screenshots in `docs/smji/` are by the owner of this repository.
The documents in `docs/smji/dokumenty/` are publicly released UKE and NASK documents, included unchanged.
