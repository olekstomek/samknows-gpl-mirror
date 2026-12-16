#include "cli_argument_parsing.h"

#include "utils.h"
#include <inttypes.h>
#include <stdbool.h>

#define DEFAULT_IMS_REALM "samknows.com"
#define DEFAULT_CODEC "pcma"
#define DEFAULT_CODEC_RATE 8000

#define DEFAULT_TEST_DURATION 10
#define DEFAULT_IMS_PORT 5060
#define DEFAULT_LOCAL_SIP_PORT 0
#define DEFAULT_LOG_LEVEL 3

/* Usage */
static const char USAGE[] =
        " PURPOSE:								    \n"
        "   This program establishes an INVITE session and media, and calculate    \n"
        "   the media quality (packet lost, jitter, rtt, etc.). \n"
        "\n"
        " USAGE:\n"
        "   siprtpjitter_client [options] 'sip://sip-account:passwd@sip-server[:port]'\n"
        "\n"
        " Program options:\n"
        "   --duration=SEC,   			-d    Set maximum call duration (default:10) \n"
        "   --disable_plc,			-C    Disable PLC (default: enabled)\n"
        "   --codec_name=CODEC,   		-c    Set codec (default:pcma) \n"
        "   --remote_sip_account=ACCOUNT,	-m    Set sip account name to be called by this client (default:none)\n"
        "   --ims_realm=REALM,   		-R    Set sip server realm (default:'samknows.com') \n"
        "   --no_register,   			-G    Do not register before call (default:disabled) \n"
        "   --ims_alt_ip=ALT_IP,   		-a    Use this ip for sip server \n"
        "   --digest_username=USERNAME,   	-u    Digest username if different from sip-account \n"
        "\n"
        " Address and ports options:\n"
        "   --local_sip_port=PORT,		-p    Set local SIP port (default: 5060)\n"
        "   --local_rtp_port=PORT,  		-r    Set RTP port (default: 0, which effectively lets pjsip use the "
        "first available port from 4000)\n"
        "   --sip_ipv6,				-I    Force ipv6 (default: disabled)\n"
        "\n"
        " Security Options:\n"
        "   --sip_tls,				-X    Use TLS and SRTP (default: disabled)\n"
        "   --enable_mediasec,			-M    Use first hop security negotiation with mediasec to negotiate "
        "the SRTP keying mechanism (default: disabled)\n"
        "   --insecure,				-i    Disable server CA certificate verification (default: enabled)\n"
        "   --ca_list_file=FILE_NAME,		-L    CA list file\n"
        "   --cert_file=FILE_NAME,		-E    Certificate file\n"
        "\n"
        " QoS options:\n"
        "   --sip_dscp=DSCP_CODE,		-s    DSCP for SIP messages (BE, CS3, CS5. Default: BE.)\n"
        "   --voice_media_dscp=DSCP_CODE,	-e    DSCP for RTP/SRTP and RTCP/SRTCP packets (BE, CS6, EF. Default: "
        "CS6)\n"
        "\n"
        " Logging Options:\n"
        "   --log_level=N,    			-l    Set log verbosity level (default=3)\n"
        "\n";

struct params params;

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

static pj_str_t local_sip_account;
static pj_str_t ims;
static uint16_t ims_port;
static pj_str_t ims_alt_ip;

/* Parse sip url formatted as: 'sip://sip-account:passwd@sip-server:port' */
static pj_status_t
parse_sip_url(pj_str_t sip_url)
{
    pj_status_t status = PJ_EINVAL;
    pj_ssize_t l;

    char* copy = strdup(sip_url.ptr);

    char* sub1 = strchr(copy, '[');
    char* sub2 = strchr(copy, ']');

    if (sub1 == NULL && sub2 == NULL) {
        const char* delim = "://@[]";
        char* pch;
        pch = strtok(sip_url.ptr, delim);
        if (pch == NULL)
            return status;

        pch = strtok(NULL, delim);
        if (pch == NULL)
            return status;
        local_sip_account = pj_str(pch);

        pch = strtok(NULL, delim);
        if (pch == NULL)
            return status;
        params.account_passwd = pj_str(pch);

        pch = strtok(NULL, delim);
        if (pch == NULL)
            return status;
        ims = pj_str(pch);

        pch = strtok(NULL, delim);
        if (pch != NULL && verify_number_format(pch))
            ims_port = atoi(pch);
        else
            ims_port = DEFAULT_IMS_PORT;
    } else if (sub1 != NULL && sub2 != NULL) {
        pj_str_t s;
        char* close_bracket = (char*)"]:";
        char* open_bracket = (char*)"@[";
        char* sip = (char*)"sip://";
        const pj_str_t port_token = pj_str(close_bracket);
        const pj_str_t ip_token = pj_str(open_bracket);
        const pj_str_t sip_token = pj_str(sip);
        sub2 = strstr(copy, port_token.ptr);
        if (sub2 == NULL)
            return status;

        if (verify_number_format(sub2 + port_token.slen))
            ims_port = atoi(sub2 + port_token.slen);

        sub1 = strstr(copy, ip_token.ptr);
        if (sub1 == NULL)
            return status;
        l = sub2 - (sub1 + ip_token.slen) + 1;
        s = pj_str(sub1 + ip_token.slen);
        pj_strncpy_with_null(&s, &s, l);
        ims = pj_str(s.ptr);

        sub1 = strchr(copy + sip_token.slen, ':');
        if (sub1 == NULL)
            return status;
        l = sub1 - (copy + sip_token.slen) + 1;
        s = pj_str(copy + sip_token.slen);
        pj_strncpy_with_null(&s, &s, l);
        local_sip_account = pj_str(s.ptr);

        sub1 = strchr(sip_url.ptr + sip_token.slen, ':');
        sub2 = strstr(sip_url.ptr, ip_token.ptr);
        l = sub2 - (sub1 + 1) + 1;
        s = pj_str(sub1 + 1);
        pj_strncpy_with_null(&s, &s, l);
        params.account_passwd = pj_str(s.ptr);
    }
    copy = NULL;
    free(copy);
    return PJ_SUCCESS;
}

static int
create_sip_uri(const char* local_sip_account, const char* ims, uint16_t port, char* output, size_t output_size)
{
    int ret = -1;

    int len = snprintf(output, output_size, "sip:%s@%s:%" PRIu16, local_sip_account, ims, port);
    if (len < 0) {
        goto error0;
    }
    if ((size_t)len >= output_size) {
        goto error0;
    }

    if (pjsua_verify_url(output) != PJ_SUCCESS) {
        goto error1;
    }

    ret = 0;

error1:
error0:
    return ret;
}

static pj_str_t remote_sip_account;

static int
create_sip_url_to_call(pj_pool_t* memory_pool, const char** result_url)
{
    int ret = -1;

    if (remote_sip_account.ptr == NULL) {
        goto error0;
    }

    char original[50];

    if (ims_alt_ip.ptr == NULL)
        pj_ansi_sprintf(original, "sip:%s@%s:%d", remote_sip_account.ptr, ims.ptr, ims_port);
    else
        pj_ansi_sprintf(original, "sip:%s@%s:%d", remote_sip_account.ptr, ims_alt_ip.ptr, ims_port);

    if (params.sip_tls)
        pj_ansi_strcat(original, ";transport=tls");

    pj_str_t uri;
    pj_strdup2_with_null(memory_pool, &uri, original);

    pj_status_t status = pjsua_verify_url(uri.ptr);
    if (status != PJ_SUCCESS) {
        goto error1;
    }

    *result_url = uri.ptr;

    ret = 0;

error1:
error0:
    return ret;
}

static int
create_sip_reg_uri(const char* ims,
                   const char* ims_override_ip,
                   uint16_t port,
                   bool is_tls,
                   char* output,
                   size_t output_size)
{
    int ret = -1;

    const char* host = ims_override_ip ? ims_override_ip : ims;

    const char* transport = is_tls ? ";transport=tls" : "";

    int len = snprintf(output, output_size, "sip:%s:%" PRIu16 "%s", host, port, transport);
    if (len < 0) {
        goto error0;
    }
    if ((size_t)len >= output_size) {
        goto error0;
    }

    if (pjsua_verify_url(output) != PJ_SUCCESS) {
        goto error1;
    }

    ret = 0;

error1:
error0:
    return ret;
}

/* Init application options */
pj_status_t
init_options(int argc, char* argv[], pj_pool_t* memory_pool)
{

    struct pj_getopt_option long_options[] = {
        { "ims_alt_ip", 1, 0, 'a' },
        { "codec_name", 1, 0, 'c' },
        { "duration", 1, 0, 'd' },
        { "help", 0, 0, 'h' },
        { "sip_ipv6", 0, 0, 'I' },
        { "sip_tls", 0, 0, 'X' },
        { "log_level", 1, 0, 'l' },
        { "remote_sip_account", 1, 0, 'm' },
        { "local_sip_port", 1, 0, 'p' },
        { "ims_realm", 1, 0, 'R' },
        { "local_rtp_port", 1, 0, 'r' },
        { "digest_username", 1, 0, 'u' },
        { "no_register", 0, 0, 'G' },
        { "disable_plc", 0, 0, 'C' },
        { "insecure", 0, 0, 'i' },
        { "ca_list_file", 1, 0, 'L' },
        { "cert_file", 1, 0, 'E' },
        { "sip_dscp", 1, 0, 's' },
        { "voice_media_dscp", 1, 0, 'e' },
        { "enable_mediasec", 0, 0, 'M' },
        { NULL, 0, 0, 0 },
    };
    int c;
    int option_index;

    /* Init defaults */
    params.duration = DEFAULT_TEST_DURATION;
    params.local_sip_port = DEFAULT_LOCAL_SIP_PORT;
    params.log_level = DEFAULT_LOG_LEVEL;
    params.ims_realm = pj_str((char*)DEFAULT_IMS_REALM);
    params.rtp_port = 0;
    params.sip_ipv6 = PJ_FALSE;
    params.sip_tls = PJ_FALSE;
    params.verify_ca_cert = PJ_TRUE;
    params.ca_list_file.ptr = NULL;
    params.cert_file.ptr = NULL;
    params.codec_name = pj_str((char*)DEFAULT_CODEC);
    params.codec_rate = DEFAULT_CODEC_RATE;
    params.digest_username.ptr = NULL;
    params.account_passwd.ptr = NULL;
    params.no_register = PJ_FALSE;
    params.disable_plc = PJ_FALSE;
    params.sip_dscp = DEFAULT_SIP_DSCP;
    params.voice_media_dscp = DEFAULT_VOICE_MEDIA_DSCP;
    params.enable_mediasec = PJ_FALSE;

    /* Parse options */
    if (argc <= 1) {
        puts(USAGE);
        exit(EXIT_SUCCESS);
    }

    pj_optind = 0;
    while ((c = pj_getopt_long(argc, argv, "a:Cc:d:E:e:HhiIL:l:Mm:p:R:r:s:u:X", long_options, &option_index)) != -1) {
        switch (c) {
            case 'a':
                ims_alt_ip = pj_str(pj_optarg);
                break;
            case 'C':
                params.disable_plc = PJ_TRUE;
                break;
            case 'c':
                params.codec_name = pj_str(pj_optarg);
                break;
            case 'd':
                params.duration = atoi(pj_optarg);
                break;
            case 'E':
                params.cert_file = pj_str(pj_optarg);
                break;
            case 'e':
                if (parse_rtp_dscp(pj_optarg, &params.voice_media_dscp) == -1) {
                    PJ_LOG(3,
                           (__FILE__, "ERROR: Unsupported DSCP \'%s\' specified for voice media packets.", pj_optarg));

                    return PJ_CLI_EINVARG;
                }
                break;
            case 'G':
                params.no_register = PJ_TRUE;
                break;
            case 'h':
                puts(USAGE);
                exit(EXIT_SUCCESS);
            case 'i':
                params.verify_ca_cert = PJ_FALSE;
                break;
            case 'I':
                params.sip_ipv6 = PJ_TRUE;
                break;
            case 'l':
                params.log_level = atoi(pj_optarg);
                break;
            case 'L':
                params.ca_list_file = pj_str(pj_optarg);
                break;
            case 'm':
                remote_sip_account = pj_str(pj_optarg);
                break;
            case 'M':
                params.enable_mediasec = PJ_TRUE;
                break;
            case 'p':
                params.local_sip_port = atoi(pj_optarg);
                break;
            case 'R':
                params.ims_realm = pj_str(pj_optarg);
                break;
            case 'r':
                params.rtp_port = atoi(pj_optarg);
                break;
            case 's':
                if (parse_sip_dscp(pj_optarg, &params.sip_dscp) == -1) {
                    PJ_LOG(3, (__FILE__, "ERROR: Unsupported DSCP \'%s\' specified for SIP messages.", pj_optarg));

                    return PJ_CLI_EINVARG;
                }
                break;
            case 'u':
                params.digest_username = pj_str(pj_optarg);
                break;
            case 'X':
                params.sip_tls = PJ_TRUE;
                break;
            default:
                puts(USAGE);
                exit(EXIT_SUCCESS);
        }
    }

    pj_status_t status = PJ_EINVAL;

    if (pj_optind < argc) {
        status = parse_sip_url(pj_str(argv[pj_optind]));
        if (status != PJ_SUCCESS) {
            goto error0;
        }
    }

    params.digest_username = (params.digest_username.ptr == NULL) ? local_sip_account : params.digest_username;

    char sip_uri[64];
    if (create_sip_uri(local_sip_account.ptr, ims.ptr, params.local_sip_port, sip_uri, sizeof(sip_uri)) != 0) {
        goto error1;
    }
    pj_str_t result;
    pj_strdup2_with_null(memory_pool, &result, sip_uri);
    params.local_id_url = result.ptr;

    if (create_sip_url_to_call(memory_pool, &params.remote_url) != 0) {
        goto error2;
    }

    if (create_sip_reg_uri(ims.ptr, ims_alt_ip.ptr, ims_port, params.sip_tls, sip_uri, sizeof(sip_uri)) != 0) {
        goto error3;
    }
    pj_strdup2_with_null(memory_pool, &result, sip_uri);
    params.registrar_url = result.ptr;

    status = PJ_SUCCESS;

error3:
error2:
error1:
error0:
    if (status != PJ_SUCCESS)
        fputs(USAGE, stderr);

    return status;
}
