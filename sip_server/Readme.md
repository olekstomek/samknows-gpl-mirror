SIP Media Latency/Loss Server (siprtpjitter_server)
===================================================

Overview
---------
siprtpjitter_server is a SIP UAS that allows establishing INVITE session and media to generate metrics on the client side.
It is generally used with siprtpjitter_client. It can also run as a media gateway connected to an IMS without registering as a UE.

 USAGE:
   siprtpjitter_server [options] 'sip://sip-account:passwd@sip-server[:port]'

Command line options
--------------------
The available options are

 Long arg                            | Short arg |    Description
-------------------------------------|-----------|----------------------------------------------------
--ims_realm=REALM,                   |    -R     |    Set IMS realm (default:'samknows.com')
--daemon_mode,                       |    -D     |    Enable daemon mode (default: disabled)
--no_register,                       |    -G     |    Do not register before call (default:disabled)
--disable_plc,                       |    -C     |    Disable PLC (default: enabled)
--ims_alt_ip=IP_ADDR,                |    -a     |    Use this ip for IMS
--digest_username=USER_NAME          |    -u     |    Digest username if different from sip-account
--sip_ipv6,                          |    -I     |    Force ipv6 (default: disabled)
**Address and port options**         |           |
--local_sip_ip_addr=IP_ADDR,         |    -i     |    Set local SIP IP address (default: IP address of the default interface)
--local_sip_port=PORT,               |    -p     |    Set local SIP port (default: 5060)
--local_rtp_ip_addr=IP_ADDR,         |    -m     |    Set local RTP IP address (default: IP address of the default interface)
--local_rtp_port=PORT,               |    -r     |    Set local RTP port (default: 0, which effectively lets pjsip use the first available port from 4000)
**Transport protocol options**       |           |
--sip_tls,                           |    -X     |    Use TLS for SIP and SRTP (default: disabled)
--sip_tcp,                           |    -t     |    Use TCP for SIP (default: disabled)
--sip_dscp_value=DSCP_CODE,          |    -s     |    DSCP for SIP messages (BE, CS3, CS5. Default: BE.)
--voice_media_dscp_value=DSCP_CODE,  |    -e     |    DSCP for RTP/SRTP and RTCP/SRTCP packets (BE, CS6, EF. Default: CS6)
**Logging options**                  |           |
--log-level=LEVEL,                   |    -l     |    Set log verbosity level (default=0, disabled)
--debug_file=FILE_NAME,              |    -f     |    Set debug log file (default: debug logging is disabled


Usage examples
---------------

Run as a media gateway connected to an IMS (note the --no_resgister option), using separate interfaces for SIP signalling and RTP media
```
./siprtpjitter_server --ims_realm ims.example.com --no_register --sip_tcp --local_sip_ip_addr 10.247.5.86 --local_sip_port 5060 --local_rtp_ip_addr 10.154.102.212 -l 3 sip://+442039999999:password@ims.example.com
```

Run as a SIP UAS registered with an IMS using separate signalling and media interfaces as well as specific ports
```
./siprtpjitter_server --ims_realm ims.example.com --sip_tcp --local_sip_ip_addr 10.247.5.86 --local_sip_port 5060 --local_rtp_ip_addr 10.154.102.212 --local_rtp_port 4321 -l 3 sip://+442039999999:password@ims.example.com
```

As above but also force IPv6
```
./siprtpjitter_server --ims_realm ims.example.com --sip_tcp --local_sip_ip_addr 10.247.5.86 --local_sip_port 5060 --local_rtp_ip_addr 10.154.102.212 --local_rtp_port 4321 --sip_ipv6 -l 3 sip://+442039999999:password@ims.example.com
```

Output Format
---------------
siprtpjitter_server does not output any metrics. If log verbosity level is set to 5 or higher, it periodically reports the number of active calls:
```
[...]08:33:53.893  siprtpjitter_server.c  0 active calls
[...]08:35:53.896  siprtpjitter_server.c  1 active calls

```
