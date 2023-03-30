#include "cli_argument_parsing.h"
#include <getopt.h>
#include <pjsip/sip_uri.h>
#include <stdbool.h>

#define DEFAULT_CODEC "pcma"
#define DEFAULT_CODEC_RATE 8000

struct params params;

static const char help_message[] = "SIP RTP Client\n"
                                   "Usage:\n"
                                   " %s [OPTION]...\n"
                                   "\n"
                                   "  -m, --remote_sip_account <sip url>\n"
                                   "                              SIP URL to call\n"
                                   "  -i, --id <sip url>          URL of local ID (used in From header)\n"
                                   "  -d, --duration <sec>        Call duration\n"
                                   "\n"
                                   " Registrar options:\n"
                                   "  -r, --registrar <sip url>   URL of registrar server\n"
                                   "  -R, --realm <realm>         Realm\n"
                                   "  -u, --username <username>   Authentication username\n"
                                   "  -p, --password <password>   Authentication password\n"
                                   "\n"
                                   " Protocol and ports options:\n"
                                   "      --local_port <port>     Local SIP TCP/UDP port\n"
                                   "      --rtp_port <port>       Local RTP port\n"
                                   "\n"
                                   "TLS options:\n"
                                   "      --use_mediasec          Use first hop security negotiation with mediasec\n"
                                   "                              to negotiate the SRTP keying mechanism\n"
                                   "      --ca_file <filename>    CA list file (if not set the certificate will\n"
                                   "                              not be verified)\n"
                                   "\n"
                                   " QoS options:\n"
                                   "      --sip_dscp <dscp>       DSCP for SIP packets: BE(default), CS3 or CS5\n"
                                   "      --media_dscp <dscp>     DSCP for media packets: BE, CS6(default) or EF\n"
                                   "\n"
                                   " Misc options:\n"
                                   "  -l, --log-level <n>         Set log verbosity level (default=0)\n"
                                   "\n";

static void
print_help(const char* name)
{
    fprintf(stderr, help_message, name);
}

static int
parse_dscp(const char* arg, dscp_t* dscp)
{
    if (strcmp(arg, "BE") == 0) {
        *dscp = DSCP_BE;
    } else if (strcmp(arg, "EF") == 0) {
        *dscp = DSCP_EF;
    } else if (strcmp(arg, "CS3") == 0) {
        *dscp = DSCP_CS3;
    } else if (strcmp(arg, "CS5") == 0) {
        *dscp = DSCP_CS5;
    } else if (strcmp(arg, "CS6") == 0) {
        *dscp = DSCP_CS6;
    } else {
        return -1;
    }

    return 0;
}

static int
parse_dscp_valid_values(const char* arg, dscp_t* dscp, dscp_t* valid_dscp_list, size_t valid_dscp_list_size)
{
    int ret = parse_dscp(arg, dscp);
    if (ret != 0) {
        return ret;
    }

    for (size_t i = 0; i < valid_dscp_list_size; ++i) {
        if (*dscp == valid_dscp_list[i]) {
            return 0;
        }
    }

    return -1;
}

static int
parse_rtp_dscp(const char* arg, dscp_t* dscp)
{
    /* These are the values BT requested. You can add more, but don't delete these */
    dscp_t valid_rtp_dscp_values[] = { DSCP_BE, DSCP_EF, DSCP_CS6 };

    return parse_dscp_valid_values(
            arg, dscp, valid_rtp_dscp_values, sizeof(valid_rtp_dscp_values) / sizeof(*valid_rtp_dscp_values));
}

static int
parse_sip_dscp(const char* arg, dscp_t* dscp)
{
    /* These are the values BT requested. You can add more, but don't delete these */
    dscp_t valid_sip_dscp_values[] = { DSCP_BE, DSCP_CS3, DSCP_CS5 };

    return parse_dscp_valid_values(
            arg, dscp, valid_sip_dscp_values, sizeof(valid_sip_dscp_values) / sizeof(*valid_sip_dscp_values));
}

static pjsip_sip_uri*
get_sip_uri(pj_pool_t* memory_pool, const char* url)
{
    pjsip_uri* uri = pjsip_parse_uri(memory_pool, (char*)url, strlen(url), 0);
    if (uri == NULL) {
        return NULL;
    }

    return pjsip_uri_get_uri(uri);
}

static int
uses_tls(pj_pool_t* memory_pool, const char* url, bool* tls)
{
    pjsip_sip_uri* remote_sip_uri = get_sip_uri(memory_pool, url);
    if (remote_sip_uri == NULL) {
        return -1;
    }

    *tls = PJSIP_URI_SCHEME_IS_SIPS(remote_sip_uri);

    if (*tls == false) {
        if (pj_strcmp2(&remote_sip_uri->transport_param, "tls") == 0) {
            *tls = true;
        }
    }

    return 0;
}

static int
uses_tls_any(pj_pool_t* memory_pool, const char* url1, const char* url2, pj_bool_t* any_tls)
{
    bool uses_tls1 = false;
    bool uses_tls2 = false;

    if (url1 != NULL) {
        if (uses_tls(memory_pool, url1, &uses_tls1) != 0) {
            goto error;
        }
    }

    if (url2 != NULL) {
        if (uses_tls(memory_pool, url2, &uses_tls2) != 0) {
            goto error;
        }
    }

    *any_tls = uses_tls1 || uses_tls2;

    return 0;

error:
    return -1;
}

static struct option longopts[] = { { "remote_sip_account", required_argument, 0, 'm' },
                                    { "id", required_argument, 0, 'i' },
                                    { "duration", required_argument, 0, 'd' },
                                    { "registrar", required_argument, 0, 'r' },
                                    { "realm", required_argument, 0, 'R' },
                                    { "username", required_argument, 0, 'u' },
                                    { "password", required_argument, 0, 'p' },
                                    { "local_port", required_argument, 0, 'S' },
                                    { "rtp_port", required_argument, 0, 'N' },
                                    { "use_mediasec", no_argument, 0, 'M' },
                                    { "ca_file", required_argument, 0, 'L' },
                                    { "sip_dscp", required_argument, 0, 'D' },
                                    { "media_dscp", required_argument, 0, 'O' },
                                    { "log-level", required_argument, 0, 'l' },
                                    { "help", no_argument, 0, 'h' },
                                    { 0, 0, 0, 0 } };

pj_status_t
init_options(int argc, char* argv[], pj_pool_t* memory_pool)
{
    params.codec_name = pj_str((char*)DEFAULT_CODEC);
    params.codec_rate = DEFAULT_CODEC_RATE;
    params.disable_plc = PJ_TRUE;
    params.sip_dscp = DEFAULT_SIP_DSCP;
    params.voice_media_dscp = DEFAULT_VOICE_MEDIA_DSCP;

    int c;
    while ((c = getopt_long(argc, argv, "d:D:hi:m:MN:l:L:O:p:r:R:S:u:", longopts, NULL)) != -1) {
        switch (c) {
            case 'd':
                params.duration = atoi(optarg);
                break;
            case 'D':
                if (parse_sip_dscp(optarg, &params.sip_dscp) == -1) {
                    goto error;
                }
                break;
            case 'h':
                goto error;
            case 'i':
                params.local_id_url = optarg;
                break;
            case 'm':
                params.remote_url = optarg;
                break;
            case 'M':
                params.enable_mediasec = PJ_TRUE;
                break;
            case 'N':
                params.rtp_port = atoi(optarg);
                break;
            case 'l':
                params.log_level = atoi(optarg);
                break;
            case 'L':
                params.ca_list_file = pj_str(optarg);
                break;
            case 'O':
                if (parse_rtp_dscp(optarg, &params.voice_media_dscp) == -1) {
                    goto error;
                }
                break;
            case 'p':
                params.account_passwd = pj_str(optarg);
                break;
            case 'r':
                params.registrar_url = optarg;
                break;
            case 'R':
                params.ims_realm = pj_str(optarg);
                break;
            case 'S':
                params.local_sip_port = atoi(optarg);
                break;
            case 'u':
                params.digest_username = pj_str(optarg);
                break;
            default:
                goto error;
        }
    }

    if (params.duration == 0) {
        goto error;
    }

    if (pjsua_verify_url(params.remote_url) != PJ_SUCCESS || pjsua_verify_url(params.local_id_url) != PJ_SUCCESS) {
        goto error;
    }

    if (uses_tls_any(memory_pool, params.remote_url, params.registrar_url, &params.sip_tls) != 0) {
        goto error;
    }

    if (params.registrar_url == NULL) {
        params.no_register = PJ_TRUE;
    }

    if (params.ca_list_file.ptr != NULL) {
        params.verify_ca_cert = PJ_TRUE;
    }

    return PJ_SUCCESS;

error:
    print_help(argv[0]);
    return PJ_CLI_EINVARG;
}
