SIP Media Latency/Loss Client (siprtpjitter_client)
===================================================

Overview
--------
This program establishes an INVITE session and media, and calculates media quality statistics listed in the Output Format section.

Tests can be run against servers and IMSs using unsecured signalling and media transport (SIP over UDP or TCP, and plain RTP) as well as those using secured signalling and media tranport (SIP over TLS, and SRTP). This client is compatible with IMSs using 3GPP mediasec based first-hop security negotiation for secured media transport. It also allows setting DSCP codes separately for signalling and voice media via command line parameters.

 USAGE:
   siprtpjitter_client [options] 'sip://sip-account:passwd@sip-server[:port]'

Command line options
--------------------
The available command line options are
```
   --duration=SEC,			-d    Set maximum call duration (default:10) 
   --disable_plc,			-C    Disable PLC (default: enabled)
   --codec_name=CODEC,			-c    Set codec (default:pcma) 
   --remote_sip_account=ACCOUNT,	-m    Set sip account name to be called by this client (default:none) 
   --ims_realm=REALM,  			-R    Set sip server realm (default:'samknows.com') 
   --no_register,   			-G    Do not register before call (default:disabled) 
   --ims_alt_ip=ALT_IP,			-a    Use this ip for sip server 
   --digest_username=USERNAME,		-u    Digest username if different from sip-account 
```
 Address and ports options:
 ```
   --local_sip_port=PORT,		-p    Set local SIP port (default: 5060)
   --local_rtp_port=PORT,  		-r    Set RTP port (default: 0, which effectively lets pjsip use the first available port from 4000)
   --sip_ipv6,				-I    Force ipv6 (default: disabled)
```
 Security Options:
```
   --sip_tls,				-X    Use TLS and SRTP (default: disabled)
   --enable_mediasec,			-M    Use RFC 3329 first hop security negotiation with mediasec to negotiate the SRTP keying mechanism (default: disabled)
   --insecure,				-i    Disable server CA certificate verification (default: enabled)
   --ca_list_file=FILE_NAME,		-L    File containing the CA root and intermediate certificate chain
   --cert_file=FILE_NAME,		-E    Client side public endpoint certificate file for outgoing TLS connection
```
 QoS options:
```
   --sip_dscp=DSCP_CODE,		-s    DSCP for SIP messages (BE, CS3, CS5. Default: BE.)
   --voice_media_dscp=DSCP_CODE,	-e    DSCP for RTP/SRTP and RTCP/SRTCP packets (BE, CS6, EF. Default: CS6)
```
 Logging Options:
```
   --log-level=N,    			-l    Set log verbosity level (default=3)
```

Protocol selection
------------------

The test is protocol agnostic. By default it will select the first address getaddrinfo() returns (base on RFC6724 in uClibc and glibc). To force the use of IPv6 use the --sip_ipv6 option.

Examples of usage
-----------------

* Latency with an explicit IMS*
```
    ./siprtpjitter_client -m +442039999999 -d 10 -a 192.168.0.10 -u +442039999999 sip://+442039999999:dummypasswd@ims.example.com
```
* Establish a 30 second call to the siprtpjitter_server on +442039999999 via an IMS (SIP/UDP, RTP)
```
    ./siprtpjitter_client -m +442039999999 "sip://+445788888888:password@ims.example.com" -R ims.example.com -u username@ims.example.com -d 30 
```
* Establish a secure 30 second call using local sip port 5061 to the siprtpjitter_server on +442039999999 via port 5061 of IMS (SIP/TLS, SRTP) using mediasec negotiation
```
    ./siprtpjitter_client -m +442039999999 "tls://+445788888888:password@[ims.example.com]:5061" -R ims.example.com -u username@ims.example.com -X -L chain.pem -p5061 -d 30 --enable_mediasec
```
* Establish a secure 30 second call to the siprtpjitter_server on +442039999999 via an IMS (SIP/TLS, SRTP) using mediasec negotiation, and with specified SIP and RTP DSCP values, but without CA certificate validation (`--insecure`)
```
    ./siprtpjitter_client -m +442039999999 "tls://+445788888888:password@[ims.example.com]:5061" -R ims.example.com -u username@ims.example.com -X --insecure -p5061 -d 30 --enable_mediasec --sip_dscp=CS3 --voice_media_dscp=EF
```

Output Format
-------------

The client reports one or more lines to stdout in the following format once the test is complete:

```
SIPRTPJITTER_CLIENT.3;<UNIX Timestamp>;<OK|FAIL>;<SIP server URL>;<Local SIP Account>;<Remote SIP Account>;<Remote SIP URL>;<Codec name>;<Codec rate>;<Call duration>;<RTT>;<DS packets>;<DS lost>;<DS discards>;<DS avg jitter>;<DS delay>;<DS MOS>;<DS current JB delay>;<DS max JB delay>;<DS burst loss flag>;<DS random loss flag>;<DS gap duration>;<DS gap density>;<DS burst duration>;<DS burst density>;<DS loss periods>;<US packets>;<US lost>;<US discards>;<US average jitter>;<US delay>;<US MOS>;<US current JB delay>;<US max JB delay>;<US burst loss flag>;<US random loss flag>;<US gap duration>;<US gap density>;<US burst duration>;<US burst density>;<US loss periods>;<Error code>;<Error code label>
```

These fields have the following definitions:

| Number | Field                | Type      | Notes                    |
|:------:|----------------------|-----------|--------------------------|
|    1   | Unix Timestamp       | Integer   | Epoch in seconds         |
|    2   | Test result          | OK / FAIL |                          |
|    3   | SIP server URL       | String    | IMS name                 |
|    4   | Local SIP Account    | String    | Local SIP account        |
|    5   | Remote SIP Account   | String    | Remote SIP account       |
|    6   | Remote SIP URL       | String    | Remote SIP URL           |
|    7   | Codec name           | String    | Codec name or empty      |
|    8   | Codec rate           | Integer   | Sample rate or empty     |
|    9   | Call duration        | Integer   | Call duration in seconds |
|   10   | RTT                  | Float     | Round-trip time in milliseconds |
|   11   | DS packets           | Integer   | Downstream total packets |
|   12   | DS lost              | Integer   | Downstream lost packets  |
|   13   | DS discards          | Integer   | Downstream dicarded packets |
|   14   | DS avg jitter        | Float     | Downstream average jitter in milliseconds |
|   15   | DS delay             | Integer   | Downstream end system delay in milliseconds |
|   16   | DS MOS               | Float     | Downstream E-model MOS   |
|   17   | DS current JB delay  | Integer   | Downstream current jitter buffer delay |
|   18   | DS max JB delay      | Integer   | Downstream max jitter buffer delay |
|   19   | DS burst loss flag   | Integer   | Downstream burst loss type flag |
|   20   | DS random loss flag  | Integer   | Downstream random loss type flag |
|   21   | DS gap duration      | Integer   | As defined in RFC3611    |
|   22   | DS gap density       | Integer   | As defined in RFC3611    |
|   23   | DS burst duration    | Integer   | As defined in RFC3611    |
|   24   | DS burst density     | Integer   | As defined in RFC3611    |
|   25   | DS loss periods      | Integer   | Number number of transitions from no loss to loss |
|   26   | US packets           | Integer   | Upstream total packets   |
|   27   | US lost              | Integer   | Upstream lost packets    |
|   28   | US discards          | Integer   | Upstream discarded packets |
|   29   | US average jitter    | Float     | Upstream average jitter in milliseconds |
|   30   | US delay             | Integer   | Upstream end system delay in milliseconds |
|   31   | US MOS               | Float     | Upstream E-modem MOS     |
|   32   | US current JB delay  | Integer   | Upstream current jitter buffer delay |
|   33   | US max JB delay      | Integer   | Upstream max jitter buffer delay |
|   34   | US burst loss flag   | Integer   | Upstream burst loss type flag |
|   35   | US random loss flag  | Integer   | Upstream random loss type flag |
|   36   | US gap duration      | Integer   | As defined in RFC3611    |
|   37   | US gap density       | Integer   | As defined in RFC3611    |
|   38   | US burst duration    | Integer   | As defined in RFC3611    |
|   39   | US burst density     | Integer   | As defined in RFC3611    |
|   40   | US loss periods      | Integer   | Number number of transitions from no loss to loss |
|   41   | Error code           | Integer   | Error code               |
|   42   | Error code label     | String    | Error code label         |

Build Dependencies
------------------
siprtpjitter_client build supports TLS and SRTP by default. For pjproject to be built with SSL and SRTP support, the --with-ssl=<SSL_INSTALL_DIR> option must specify the correct install location of libssl. If libssl is not found at the specified location, the build still succeeds but with no SSL or SRTP support.

Pjproject configure script output will clearly show whethere libssl was found:
```
[...] Using SSL prefix... /opt/samknows/install/sklib
[...] checking for OpenSSL installations..
[...] checking openssl/ssl.h usability... yes
[...] checking openssl/ssl.h presence... yes
[...] checking for openssl/ssl.h... yes
[...] checking for ERR_load_BIO_strings in -lcrypto... yes
[...] checking for SSL_CTX_new in -lssl... yes
[...] OpenSSL library found, SSL support enabled

```
or not found: 
```
[...] Using SSL prefix... /opt/samknows/install/sklib
[...] checking for OpenSSL installations..
[...] checking openssl/ssl.h usability... no
[...] checking openssl/ssl.h presence... no
[...] checking for openssl/ssl.h... no
[...] checking for ERR_load_BIO_strings in -lcrypto... no
[...] checking for SSL_CTX_new in -lssl... no
[...] ** OpenSSL libraries not found **
[...] checking for arm-buildroot-linux-gnueabi-pkg-config... no
[...] checking for pkg-config... pkg-config
[...] checking for GnuTLS installations..
[...] checking gnutls/gnutls.h usability... no
[...] checking gnutls/gnutls.h presence... no
[...] checking for gnutls/gnutls.h... no
[...] checking for gnutls_certificate_set_x509_system_trust in -lgnutls... no
[...] ** No GnuTLS libraries found, disabling SSL support **
```

Pjproject config_site.h
-----------------------
Pjproject must be built with the following settings in config_site.h:
```
#define PJMEDIA_HAS_RTCP_XR 1           /* Enable RTCP extended reports */
#define PJMEDIA_STREAM_ENABLE_XR 1      /* Enable RTCP extended reports by default in pjmedia_stream_info */
#define PJMEDIA_HAS_SRTP 1              /* Enable Secure RTP */
#define PJMEDIA_RTCP_INTERVAL 1000      /* Change this to set the interval between RTCP packets in ms */
#define PJMEDIA_SRTP_HAS_SDES 1         /* Enable SDES keying */
#define PJSIP_AUTH_HEADER_CACHING 1     /* Cache auth and proxy-headers so that they can be resent in future requests */
#define PJSIP_AUTH_AUTO_SEND_NEXT 1     /* Proactively send auth/proxy auth headers in subsequent requests, without this the auth headers are only sent in response to a 401/407 */
#define PJSIP_HAS_DIGEST_AKA_AUTH 1     /* Enable IMS/3GPP digest AKA authentication */

```
