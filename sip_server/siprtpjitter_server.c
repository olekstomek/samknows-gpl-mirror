/* $Id: siprtp.c 5035 2015-03-27 06:17:27Z nanang $ */
/*
 * Copyright (C) 2008-2011 Teluu Inc. (http://www.teluu.com)
 * Copyright (C) 2003-2008 Benny Prijono <benny@prijono.org>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 */

/* Usage */
static const char* USAGE =
        " PURPOSE:								    \n"
        "   This program establishes SIP REGISTER and processes incoming calls. \n"
        "\n"
        " USAGE:\n"
        "   siprtpjitter_server [options] 'sip://sip-account:passwd@sip-server[:port]'\n"
        "\n"
        " Program options:\n"
        "   --ims_realm=REALM,   			-R    Set IMS realm (default:'samknows.com') \n"
        "   --no_register,				-G    Do not register before call (default:disabled) \n"
        "   --disable_plc,				-C    Disable PLC (default: enabled)\n"
        "   --ims_alt_ip=IP_ADDR,			-a    Use this ip for IMS \n"
        "   --digest_username=USER_NAME,		   	-u    Digest username if different from sip-account \n"
        "\n"
        " Address and ports options:\n"
        "   --local_sip_ip_addr=IP_ADDR,			-i    Set local SIP IP address (default: IP address of "
        "the default interface)\n"
        "   --local_sip_port=PORT,			-p    Set local SIP port (default: 5060)\n"
        "   --local_rtp_ip_addr=IP_ADDR,			-m    Set local RTP IP address (default: IP address of "
        "the default interface)\n"
        "   --local_rtp_port=PORT,		  	-r    Set local RTP port (default: 0, which effectively lets "
        "pjsip use the first available port from 4000)\n"
        "   --sip_ipv6,					-I    Force ipv6 (default: disabled)\n"
        "\n"
        " QoS options:\n"
        "   --sip_dscp_value=DSCP_CODE,			-s    DSCP for SIP messages (BE, CS3, CS5. Default: BE.)\n"
        "   --voice_media_dscp_value=DSCP_CODE,		-e    DSCP for RTP/SRTP and RTCP/SRTCP packets (BE, CS6, EF. "
        "Default: CS6)\n"
        "\n"
        " Logging Options:\n"
        "   --log-level=LOG_LEVEL,    			-l    Set log verbosity level (default=0, disabled)\n"
        "   --debug_file=FILE_NAME,    			-f    Set debug log file (default: debug logging is disabled)\n"
        "\n";

int error_code;
static char error_buf[300];

/* Include all headers. */
#include <pj/config.h>
#include <pj/string.h>
#include <pjlib-util.h>
#include <pjlib.h>
#include <pjmedia-codec.h>
#include <pjmedia.h>
#include <pjsip.h>
#include <pjsip/sip_types.h>
#include <pjsip_ua.h>
#include <pjsua-lib/pjsua.h>
#include <stdlib.h>

#include "error_code.h"
#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <signal.h>
#include <stdbool.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/sysinfo.h>
#include <syslog.h>
#include <time.h>
#include <unistd.h>

#if PJ_HAS_HIGH_RES_TIMER == 0
#error "High resolution timer is needed for this sample"
#endif

#define THIS_FILE "siprtpjitter_server.c"

#define DEFAULT_IMS_REALM "samknows.com"

#define DEFAULT_IMS_PORT 5060
#define DEFAULT_LOCAL_SIP_PORT 5991
#define DEFAULT_LOG_LEVEL 0

#define MAX_CALL_DURATION_SECS 120
#define IMS_MIN_EXPIRES 3600

/* Max randomized value to be added/substracted to/from the registration retry
 * interval specified in reg_retry_interval and reg_first_retry_interval, in
 * second. */
#define REGISTRATION_RETRY_RANDOM_INTERVAL 0
/* Interval for the first registration retry, in second. */
#define REGISTRATION_FIRST_RETRY_INTERVAL 30
/* Interval of auto registration retry upon registration failure, in second. */
#define REGISTRATION_RETRY_INTERVAL 30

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
static struct params
{
    pjsua_acc_config cfg;
    pjsua_acc_id acc_id;
    pj_str_t ims;
    unsigned ims_port;
    pj_str_t local_sip_ip_addr;
    unsigned local_sip_port;
    pj_str_t local_sip_account;
    pj_str_t account_passwd;
    unsigned log_level;
    pj_str_t local_rtp_ip_addr;
    unsigned local_rtp_port;
    pj_pool_t* pool;
    pj_bool_t exiting;
    pj_str_t ims_realm;
    pj_time_val call_expires[PJSUA_MAX_CALLS];
    pj_str_t ims_alt_ip;
    pj_bool_t sip_ipv6;
    pj_str_t digest_username;
    pj_bool_t no_register;
    pj_str_t debug_file;
    pj_bool_t disable_plc;
    dscp_t sip_dscp;
    dscp_t voice_media_dscp;
} params;

static void
unregister()
{
    params.exiting = PJ_TRUE;
    pjsua_acc_set_registration(params.acc_id, PJ_FALSE);
}

/* Display error and exit application */
static void
clean_exit()
{
    fprintf(stdout, "%s", error_buf);
    params.exiting = PJ_TRUE;
    if (params.pool) {
        pj_pool_release(params.pool);
        params.pool = NULL;
    }

    /* Destroy pjsua */
    pj_log_set_level(0);
    pjsua_destroy();
    exit(0);
}

/* Callback called by the library upon receiving incoming call */
static void
on_incoming_call(pjsua_acc_id acc_id, pjsua_call_id call_id, pjsip_rx_data* rdata)
{
    PJ_UNUSED_ARG(acc_id);
    PJ_UNUSED_ARG(rdata);

    pjsua_call_info ci;
    pjsua_call_get_info(call_id, &ci);

    PJ_LOG(5,
           (THIS_FILE,
            "Incoming call from %.*s to account %d!!",
            (int)ci.remote_info.slen,
            ci.remote_info.ptr,
            acc_id));

    /* Automatically answer incoming calls with 200/OK */
    pjsua_call_answer2(call_id, NULL, 200, NULL, NULL);

    pj_time_val delay;
    delay.sec = MAX_CALL_DURATION_SECS;
    delay.msec = 0;
    pj_gettimeofday(&params.call_expires[call_id]);
    PJ_TIME_VAL_ADD(params.call_expires[call_id], delay);
}

/* Callback called by the library when call's state has changed */
static void
on_call_state(pjsua_call_id call_id, pjsip_event* e)
{
    PJ_UNUSED_ARG(e);
    pjsua_call_info ci;
    pjsua_call_get_info(call_id, &ci);
    PJ_LOG(5, (THIS_FILE, "Call %d state=%.*s", call_id, (int)ci.state_text.slen, ci.state_text.ptr));

    if (ci.state == PJSIP_INV_STATE_CONFIRMED) {
        pj_time_val delay;
        delay.sec = MAX_CALL_DURATION_SECS;
        delay.msec = 0;
        pj_gettimeofday(&params.call_expires[call_id]);
        PJ_TIME_VAL_ADD(params.call_expires[call_id], delay);
    }
}

/* Callback called by the library when call's media state has changed */
static void
on_call_media_state(pjsua_call_id call_id)
{
    pjsua_call_info ci;
    pjsua_call_get_info(call_id, &ci);

    if (ci.media_status == PJSUA_CALL_MEDIA_ACTIVE) {
        pjsua_conf_connect(ci.conf_slot, 0);
        pjsua_conf_connect(0, ci.conf_slot);
    }
}

int
verify_number_format(char* ns)
{
    int i = 0, dot_count = 0;
    int len = strlen(ns);
    for (i = 0; i < len; ++i) {
        if ((*(ns + i)) == '.') {
            dot_count++;
            if (dot_count == 1)
                continue;
            else
                return PJ_FALSE;
        } else if ((*(ns + i)) == 'K' || (*(ns + i)) == 'k') {
            break;
        } else if ((*(ns + i)) == 'M' || (*(ns + i)) == 'm') {
            break;
        } else if (!isdigit(*(ns + i)))
            return PJ_FALSE;
    }
    return PJ_TRUE;
}

static pj_status_t
parse_sip_url(pj_str_t sip_url)
{
    //	static const char *ERR_MSG = "Expected sip url format: 'sip://sip-account:passwd@sip-server:port'\nor
    //'sip://sip-account:passwd@[ipv6 address]:port'";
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
        params.local_sip_account = pj_str(pch);

        pch = strtok(NULL, delim);
        if (pch == NULL)
            return status;
        params.account_passwd = pj_str(pch);

        pch = strtok(NULL, delim);
        if (pch == NULL)
            return status;
        params.ims = pj_str(pch);

        pch = strtok(NULL, delim);
        if (pch != NULL && verify_number_format(pch))
            params.ims_port = atoi(pch);
        else
            params.ims_port = DEFAULT_IMS_PORT;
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
            params.ims_port = atoi(sub2 + port_token.slen);

        sub1 = strstr(copy, ip_token.ptr);
        if (sub1 == NULL)
            return status;
        l = sub2 - (sub1 + ip_token.slen) + 1;
        s = pj_str(sub1 + ip_token.slen);
        pj_strncpy_with_null(&s, &s, l);
        params.ims = pj_str(s.ptr);

        sub1 = strchr(copy + sip_token.slen, ':');
        if (sub1 == NULL)
            return status;
        l = sub1 - (copy + sip_token.slen) + 1;
        s = pj_str(copy + sip_token.slen);
        pj_strncpy_with_null(&s, &s, l);
        params.local_sip_account = pj_str(s.ptr);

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
    assert(arg);
    assert(dscp);
    /* These are the values BT requested. You can add more, but don't delete these */
    dscp_t valid_rtp_dscp_values[] = { DSCP_BE, DSCP_EF, DSCP_CS6 };

    return parse_dscp_valid_values(
            arg, dscp, valid_rtp_dscp_values, sizeof(valid_rtp_dscp_values) / sizeof(*valid_rtp_dscp_values));
}

static int
parse_sip_dscp(const char* arg, dscp_t* dscp)
{
    assert(arg);
    assert(dscp);
    /* These are the values BT requested. You can add more, but don't delete these */
    dscp_t valid_sip_dscp_values[] = { DSCP_BE, DSCP_CS3, DSCP_CS5 };

    return parse_dscp_valid_values(
            arg, dscp, valid_sip_dscp_values, sizeof(valid_sip_dscp_values) / sizeof(*valid_sip_dscp_values));
}

/* Init application options */
static pj_status_t
init_options(int argc, char* argv[])
{
    struct pj_getopt_option long_options[] = {
        { "ims_alt_ip", 1, 0, 'a' },
        { "debug_file", 1, 0, 'f' },
        { "no_register", 0, 0, 'G' },
        { "log_level", 1, 0, 'l' },
        { "local_sip_port", 1, 0, 'p' },
        { "local_sip_ip_addr", 1, 0, 'i' },
        { "ims_realm", 1, 0, 'R' },
        { "local_rtp_ip_addr", 1, 0, 'm' },
        { "local_rtp_port", 1, 0, 'r' },
        { "digest_username", 1, 0, 'u' },
        { "disable_plc", 0, 0, 'C' },
        { "sip_dscp_value", 1, 0, 's' },
        { "voice_media_dscp_value", 1, 0, 'e' },
        { NULL, 0, 0, 0 },
    };
    int c;
    int option_index;

    /* Init defaults */
    params.local_sip_port = DEFAULT_LOCAL_SIP_PORT;
    params.local_sip_ip_addr.ptr = NULL;
    params.log_level = DEFAULT_LOG_LEVEL;
    params.ims_realm = pj_str((char*)DEFAULT_IMS_REALM);
    params.local_rtp_port = 0;
    params.local_rtp_ip_addr.ptr = NULL;
    params.local_sip_account.ptr = NULL;
    params.debug_file.ptr = NULL;
    params.digest_username.ptr = NULL;
    params.account_passwd.ptr = NULL;
    params.exiting = PJ_FALSE;
    params.sip_ipv6 = PJ_FALSE;
    params.no_register = PJ_FALSE;
    params.ims_alt_ip.ptr = NULL;
    params.disable_plc = PJ_FALSE;
    params.sip_dscp = DEFAULT_SIP_DSCP;
    params.voice_media_dscp = DEFAULT_VOICE_MEDIA_DSCP;
    pj_bzero(&params.call_expires, sizeof(params.call_expires));

    /* Parse options */
    pj_optind = 0;
    while ((c = pj_getopt_long(argc, argv, "a:Ce:f:Gi:l:m:p:R:r:s:u:", long_options, &option_index)) != -1) {
        switch (c) {
            case 'a':
                params.ims_alt_ip = pj_str(pj_optarg);
                break;
            case 'C':
                params.disable_plc = PJ_TRUE;
                break;
            case 'e':
                if (parse_rtp_dscp(pj_optarg, &params.voice_media_dscp) == -1) {
                    PJ_LOG(3,
                           (THIS_FILE, "ERROR: Unsupported DSCP \'%s\' specified for voice media packets.", pj_optarg));

                    return PJ_CLI_EINVARG;
                }
                break;
            case 'f':
                params.debug_file = pj_str(pj_optarg);
                break;
            case 'i':
                params.local_sip_ip_addr = pj_str(pj_optarg);
                break;
            case 'G':
                params.no_register = PJ_TRUE;
                break;
            case 'l':
                params.log_level = atoi(pj_optarg);
                break;
            case 'm':
                params.local_rtp_ip_addr = pj_str(pj_optarg);
                break;
            case 'p':
                params.local_sip_port = atoi(pj_optarg);
                break;
            case 'R':
                params.ims_realm = pj_str(pj_optarg);
                break;
            case 'r':
                params.local_rtp_port = atoi(pj_optarg);
                break;
            case 's':
                if (parse_sip_dscp(pj_optarg, &params.sip_dscp) == -1) {
                    PJ_LOG(3, (THIS_FILE, "ERROR: Unsupported DSCP \'%s\' specified for SIP messages.", pj_optarg));

                    return PJ_CLI_EINVARG;
                }
                break;
            case 'u':
                params.digest_username = pj_str(pj_optarg);
                break;
            default:
                return PJ_EINVAL;
        }
    }

    pj_status_t status = PJ_EINVAL;

    if (pj_optind < argc) {
        status = parse_sip_url(pj_str(argv[pj_optind]));
    }
    params.digest_username = (params.digest_username.ptr == NULL) ? params.local_sip_account : params.digest_username;
    pj_ansi_sprintf(error_buf, "Server error - ");
    return status;
}

static void
disable_plc()
{
    const pjmedia_codec_info* codec_info[PJMEDIA_CODEC_MGR_MAX_CODECS];
    pjmedia_codec_mgr* codec_mgr;
    codec_mgr = pjmedia_endpt_get_codec_mgr(pjsua_get_pjmedia_endpt());
    pj_str_t codec_id = pj_str((char*)"");
    unsigned i = 0, count = PJMEDIA_CODEC_MGR_MAX_CODECS;
    pj_status_t status = pjmedia_codec_mgr_find_codecs_by_id(codec_mgr, &codec_id, &count, codec_info, NULL);
    for (i = 0; i < count; ++i) {
        pjmedia_codec_param codec_param;
        status = pjmedia_codec_mgr_get_default_param(codec_mgr, codec_info[i], &codec_param);
        codec_param.setting.plc = PJ_FALSE;
        status = pjmedia_codec_mgr_set_default_param(codec_mgr, codec_info[i], &codec_param);
    }
}

static void
add_credentials(pjsua_acc_config* cfg)
{
    cfg->cred_count = 1;
    cfg->cred_info[0].realm = params.ims_realm;
    cfg->cred_info[0].scheme = pj_str((char*)"digest");

    cfg->cred_info[0].username = params.digest_username;

    cfg->cred_info[0].data_type = PJSIP_CRED_DATA_PLAIN_PASSWD;
    cfg->cred_info[0].data = params.account_passwd;
}

static void
configure_rtp(pjsua_transport_config* cfg)
{
    cfg->public_addr = params.local_rtp_ip_addr;
    cfg->bound_addr = params.local_rtp_ip_addr;
    cfg->port = params.local_rtp_port;
    cfg->port_range = 0;

    cfg->sockopt_params.cnt = 1;
    cfg->sockopt_params.options[0].level = SOL_SOCKET;
    int on = 1;
    cfg->sockopt_params.options[0].optlen = sizeof(on);
    cfg->sockopt_params.options[0].optname = PJ_SO_REUSEADDR;
    cfg->sockopt_params.options[0].optval = (char*)&on;

    /* pjsip dscp type enum does not support DSCP EF (Expedited forwarding / high priority)
       so we can not simply set qos_type using a pre-existing EF enum */
    cfg->qos_params.flags = PJ_QOS_PARAM_HAS_DSCP;
    cfg->qos_params.dscp_val = params.voice_media_dscp;
}

static void
configure_registration(pjsua_acc_config* cfg)
{
    char reg_uri[50];

    if (params.ims_alt_ip.ptr == NULL)
        pj_ansi_sprintf(reg_uri, "sip:%s:%d", params.ims.ptr, params.ims_port);
    else
        pj_ansi_sprintf(reg_uri, "sip:%s:%d", params.ims_alt_ip.ptr, params.ims_port);
    pj_strdup2_with_null(params.pool, &cfg->reg_uri, reg_uri);
    pj_status_t status = pjsua_verify_url(cfg->reg_uri.ptr);
    if (status != PJ_SUCCESS) {
        error_code = INVALID_ARGUMENT;
        pj_ansi_sprintf(error_buf, "%s%d - %s\n", error_buf, error_code, error_msgs[error_code]);
        clean_exit();
    }

    cfg->register_on_acc_add = !params.no_register;
    cfg->reg_timeout = IMS_MIN_EXPIRES;

    /* Parameters for retrying registration */
#if PJ_VERSION_NUM >= ((2 << 24) | (4 << 16))
    cfg->reg_retry_random_interval = REGISTRATION_RETRY_RANDOM_INTERVAL;
#endif
    cfg->reg_first_retry_interval = REGISTRATION_FIRST_RETRY_INTERVAL;
    cfg->reg_retry_interval = REGISTRATION_RETRY_INTERVAL;
}

static pj_str_t
create_account_url()
{
    pj_str_t result;

    char acc_uri[50];
    pj_ansi_sprintf(acc_uri, "sip:%s@%s:%d", params.local_sip_account.ptr, params.ims.ptr, params.local_sip_port);
    pj_strdup2_with_null(params.pool, &result, acc_uri);
    pj_status_t status = pjsua_verify_url(result.ptr);
    if (status != PJ_SUCCESS) {
        error_code = INVALID_ARGUMENT;
        pj_ansi_sprintf(error_buf, "%s%d - %s\n", error_buf, error_code, error_msgs[error_code]);
        clean_exit();
    }

    return result;
}

static pj_str_t
create_contact_uri()
{
    pj_str_t result;

    result.ptr = pj_pool_alloc(params.pool, PJSIP_MAX_URL_SIZE);
    result.slen = pj_ansi_snprintf(result.ptr,
                                   PJSIP_MAX_URL_SIZE,
                                   "<sip:%s@%s:%d>",
                                   params.local_sip_account.ptr,
                                   params.local_sip_ip_addr.ptr,
                                   params.local_sip_port);

    return result;
}

static void
create_account()
{
    pjsua_acc_config_default(&params.cfg);

    params.cfg.id = create_account_url();

    if (params.local_sip_ip_addr.ptr != NULL) {
        /* Since we can't tell to pjsip what IP/interface to use to create the URI we need to create it ourselves */
        params.cfg.force_contact = create_contact_uri();
    }

    add_credentials(&params.cfg);

    configure_rtp(&params.cfg.rtp_cfg);

    configure_registration(&params.cfg);

    if (params.sip_ipv6) {
        params.cfg.ipv6_media_use = PJSUA_IPV6_ENABLED;
    }

    pj_status_t status = pjsua_acc_add(&params.cfg, PJ_TRUE, &params.acc_id);
    if (status != PJ_SUCCESS) {
        error_code = PJSUA_ACC_ADD;
        pj_ansi_sprintf(error_buf, "%s%d - %s\n", error_buf, error_code, error_msgs[error_code]);
        clean_exit();
    }
    PJ_LOG(5, (THIS_FILE, "Added account: %d", params.acc_id));
}

static pjsua_transport_config
create_transport_config()
{
    pjsua_transport_config cfg;
    pjsua_transport_config_default(&cfg);

    cfg.public_addr = params.local_sip_ip_addr;
    cfg.bound_addr = params.local_sip_ip_addr;
    cfg.port = params.local_sip_port;
    cfg.port_range = 0;

    cfg.sockopt_params.cnt = 1;
    cfg.sockopt_params.options[0].level = SOL_SOCKET;
    int on = 1;
    cfg.sockopt_params.options[0].optlen = sizeof(on);
    cfg.sockopt_params.options[0].optname = SO_REUSEADDR;
    cfg.sockopt_params.options[0].optval = (char*)&on;

    pj_qos_params* qos_params_ptr = &(cfg.qos_params);
    qos_params_ptr->flags = PJ_QOS_PARAM_HAS_DSCP;
    qos_params_ptr->dscp_val = params.sip_dscp;

    return cfg;
}

static int
create_transports()
{
    pjsua_transport_config cfg = create_transport_config();

    pjsip_transport_type_e tcp_transport = PJSIP_TRANSPORT_TCP;
    pjsip_transport_type_e udp_transport = PJSIP_TRANSPORT_UDP;
    if (params.sip_ipv6) {
        tcp_transport += PJSIP_TRANSPORT_IPV6;
        udp_transport += PJSIP_TRANSPORT_IPV6;
    }

    if (pjsua_transport_create(tcp_transport, &cfg, NULL) != PJ_SUCCESS) {
        return -1;
    }

    if (pjsua_transport_create(udp_transport, &cfg, NULL) != PJ_SUCCESS) {
        return -1;
    }

    return 0;
}

static pjsua_config
init_pjsua_config()
{
    pjsua_config cfg;

    pjsua_config_default(&cfg);
    cfg.cb.on_incoming_call = &on_incoming_call;
    cfg.cb.on_call_media_state = &on_call_media_state;
    cfg.cb.on_call_state = &on_call_state;
    cfg.max_calls = PJSUA_MAX_CALLS;

    return cfg;
}

static pjsua_media_config
init_pjsua_media_config()
{
    pjsua_media_config media_cfg;

    pjsua_media_config_default(&media_cfg);
    media_cfg.no_vad = PJ_TRUE;
    media_cfg.ec_tail_len = 0;
    media_cfg.thread_cnt = get_nprocs();
    media_cfg.jb_max = 100;
    media_cfg.clock_rate = 8000;

    return media_cfg;
}

static int
init_pjsua()
{
    pjsua_config cfg = init_pjsua_config();
    pjsua_media_config media_cfg = init_pjsua_media_config();

    if (pjsua_init(&cfg, NULL, &media_cfg) != PJ_SUCCESS) {
        return -1;
    }

    return 0;
}

static bool
should_use_ipv6()
{
    bool result = false;

    pj_status_t status;

    unsigned count;
    pj_addrinfo ai[8];
    count = PJ_ARRAY_SIZE(ai);
    int af = pj_AF_UNSPEC();
    if (params.ims_alt_ip.ptr == NULL)
        status = pj_getaddrinfo(af, &params.ims, &count, ai);
    else
        status = pj_getaddrinfo(af, &params.ims_alt_ip, &count, ai);
    if (status == PJ_SUCCESS) {
        unsigned i;
        for (i = 0; i < count; ++i) {
            status = PJ_ERESOLVE;
            const pj_addr_hdr* h = (const pj_addr_hdr*)&ai[i].ai_addr;
            status = PJ_SUCCESS;
            if (h->sa_family == pj_AF_INET6())
                result = PJ_TRUE;
            break;
        }
    }

    return result;
}

static int
pjsua_disable_telephone_event()
{
    pjmedia_endpt* endpoint = pjsua_get_pjmedia_endpt();
    if (endpoint == NULL) {
        return -1;
    }

    int val = PJ_FALSE;
    pjmedia_endpt_set_flag(endpoint, PJMEDIA_ENDPT_HAS_TELEPHONE_EVENT_FLAG, &val);

    return 0;
}

int
main(int argc, char* argv[])
{
    pj_status_t status;

    /* Get command line options */
    status = init_options(argc, argv);
    if (status != PJ_SUCCESS) {
        error_code = INVALID_ARGUMENT;
        pj_ansi_sprintf(error_buf, "%s%d - %s\n", error_buf, error_code, error_msgs[error_code]);
        puts(error_buf);
        puts(USAGE);
        return 1;
    }

    pj_log_set_level(params.log_level);

    /* Create pjsua first! */
    status = pjsua_create();
    if (status != PJ_SUCCESS) {
        error_code = PJSUA_CREATE;
        pj_ansi_sprintf(error_buf, "%s%d - %s\n", error_buf, error_code, error_msgs[error_code]);
        clean_exit();
    }

    if (init_pjsua() != 0) {
        error_code = PJSUA_INIT;
        pj_ansi_sprintf(error_buf, "%s%d - %s\n", error_buf, error_code, error_msgs[error_code]);
        clean_exit();
    }

    params.sip_ipv6 = should_use_ipv6();

    if (create_transports() != 0) {
        error_code = PJSUA_TRANSPORT_CREATE;
        pj_ansi_sprintf(error_buf, "%s%d - %s\n", error_buf, error_code, error_msgs[error_code]);
        clean_exit();
    }

    pjsua_set_null_snd_dev();

    /* Create application pool for misc. */
    params.pool = pjsua_pool_create("params", 1000, 1000);
    if (params.pool == NULL) {
        error_code = PJPOOL_CREATE;
        pj_ansi_sprintf(error_buf, "%s%d - %s\n", error_buf, error_code, error_msgs[error_code]);
        clean_exit();
    }

    create_account();

    if (params.disable_plc)
        disable_plc();

    if (pjsua_disable_telephone_event() != 0) {
        exit(EXIT_FAILURE);
    }

    /* Initialization is done, now start pjsua */
    status = pjsua_start();
    if (status != PJ_SUCCESS) {
        error_code = PJSUA_START;
        pj_ansi_sprintf(error_buf, "%s%d - %s\n", error_buf, error_code, error_msgs[error_code]);
        clean_exit();
    }

    pj_time_val cleanup_time;
    pj_gettimeofday(&cleanup_time);
    pj_time_val delay;
    delay.sec = MAX_CALL_DURATION_SECS;
    delay.msec = 0;
    PJ_TIME_VAL_ADD(cleanup_time, delay);

    for (;;) {
        pj_thread_sleep(10);

        pj_time_val now;
        pj_gettimeofday(&now);
        if (!PJ_TIME_VAL_LTE(now, cleanup_time)) {
            unsigned i, active_calls = pjsua_call_get_count();
            PJ_LOG(5, (THIS_FILE, "%d active calls", active_calls));
            pjsua_call_id call_ids[PJSUA_MAX_CALLS];
            unsigned call_cnt = PJ_ARRAY_SIZE(call_ids);
            pj_bzero(&call_ids, sizeof(call_ids));
            pjsua_enum_calls(call_ids, &call_cnt);
            for (i = 0; i < call_cnt; ++i) {
                pj_bool_t active = pjsua_call_is_active(call_ids[i]);
                if (active && !PJ_TIME_VAL_LTE(now, params.call_expires[call_ids[i]])) {
                    PJ_LOG(5, (THIS_FILE, "Hanging up expired call %d", call_ids[i]));
                    pjsua_call_hangup(call_ids[i], 0, NULL, NULL);
                }
            }
            pj_gettimeofday(&cleanup_time);
            PJ_TIME_VAL_ADD(cleanup_time, delay);
        }
    }
    if (!params.no_register)
        unregister();
}
