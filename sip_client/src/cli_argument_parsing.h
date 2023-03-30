#pragma once

#include <pjsua-lib/pjsua.h>

typedef enum dscp_t
{
    DSCP_BE = 0x00,  /* Best effort */
    DSCP_CS3 = 0x18, /* Class Selector 3 (Broadcast TV & live events) */
    DSCP_CS5 = 0x28, /* Class Selector 5 (IP Telephony signaling) */
    DSCP_CS6 = 0x30, /* Class Selector 6 (Network routing) */
    DSCP_EF = 0x2E,  /* Expedited Forwarding (IP Telephony bearer) */
    DEFAULT_SIP_DSCP = DSCP_BE,
    DEFAULT_VOICE_MEDIA_DSCP = DSCP_CS6,
} dscp_t;

/* Application's global variables */
struct params
{
    unsigned duration;
    const char* registrar_url;
    unsigned local_sip_port;
    const char* local_id_url;
    pj_str_t account_passwd;
    const char* remote_url;
    pj_str_t codec_name;
    unsigned long codec_rate;
    unsigned log_level;
    unsigned rtp_port;
    pj_str_t ims_realm;
    pj_bool_t sip_ipv6;
    pj_bool_t sip_tls;
    pj_bool_t verify_ca_cert;
    pj_str_t ca_list_file;
    pj_str_t cert_file;
    pj_str_t digest_username;
    pj_bool_t no_register;
    pj_bool_t disable_plc;
    dscp_t sip_dscp;
    dscp_t voice_media_dscp;
    pj_bool_t enable_mediasec;
};

extern struct params params;

pj_status_t
init_options(int argc, char* argv[], pj_pool_t* memory_pool);
