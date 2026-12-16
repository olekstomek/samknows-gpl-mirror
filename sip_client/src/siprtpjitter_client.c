/* $Id: siprtp.c 5035 2015-03-27 06:17:27Z nanang $ */
/*
 * Copyright (C) 2008-2011 Teluu Inc. (http://www.teluu.com)
 * Copyright (C) 2003-2008 Benny Prijono <benny@prijono.org>
 * Copyright (C) 2008-2017, SamKnows, Ltd.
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

#define _GNU_SOURCE

#define STATS_BUF_SIZE (1024 * 10)
static char info_buf[STATS_BUF_SIZE];

/* Include all headers. */
#include "cli_argument_parsing.h"
#include "error_code.h"
#include "utils.h"
#include "features.h"

#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <limits.h>
#include <math.h>
#include <netdb.h>
#include <pj/string.h>
#include <pjlib-util.h>
#include <pjlib.h>
#include <pjmedia-codec.h>
#include <pjmedia.h>
#include <pjmedia/types.h>
#include <pjsip.h>
#include <pjsip/sip_types.h>
#include <pjsip_ua.h>
#include <pjsua-lib/pjsua.h>
#include <signal.h>
#include <stdbool.h>
#include <stdlib.h>
#include <sys/resource.h>
#include <syslog.h>
#include <time.h>

#if PJ_HAS_HIGH_RES_TIMER == 0
#error "High resolution timer is needed for this sample"
#endif

#define THIS_FILE "siprtpjitter_client.c"

#define DEFAULT_USER_AGENT "sksiprtpjitter_client"

#define TESTSTRING "SIPRTPJITTER_CLIENT"
#define VERSIONSTRING ".3"
int ip_family = 0;
#define IPVSTRING (AF_INET6 == ip_family) ? "6" : ""
#define SETIPV(f) (ip_family = f)

#define CLIENT_TIMEOUT_SECS 20
#define UNREGISTER_TIMEOUT 5000

#ifdef PJMEDIA_AUDIO_DEV_HAS_NULL_AUDIO
#undef PJMEDIA_AUDIO_DEV_HAS_NULL_AUDIO
#endif
#define PJMEDIA_AUDIO_DEV_HAS_NULL_AUDIO 1
#define IMS_MIN_EXPIRES 3600

struct global_data
{
    pjsua_acc_config cfg;
    pjsua_acc_id acc_id;
    pj_pool_t* pool;
    pj_bool_t exiting;
    pjsua_call_id call_id;
    unsigned med_idx;
    pjmedia_transport* med_tp;
    pjmedia_stream* strm;
    pjsip_regc* regc;
};

static struct global_data global_data;

static enum { ON_CALL, ENDING_CALL, ENDED_CALL, UNREGISTERING, UNREGISTERED, TIMED_OUT } state;

static void
unregister()
{
    global_data.exiting = PJ_TRUE;
    pjsua_acc_set_registration(global_data.acc_id, PJ_FALSE);
}

/* Display error and exit application */
static void
clean_exit()
{
    global_data.exiting = PJ_TRUE;
    if (global_data.pool) {
        pj_pool_release(global_data.pool);
        global_data.pool = NULL;
    }

    /* Destroy pjsua */
    pj_log_set_level(0);
    pjsua_destroy();
    exit(0);
}

#if defined(PJMEDIA_HAS_RTCP_XR) && (PJMEDIA_HAS_RTCP_XR != 0)
static double
calculate_MOS_CQ(double t, double ta, double ppl, unsigned int is_bursty)
{
    double mos = 0;

    static const double nc = -70.0;

    double tr = 2 * t;
    static const double nfor = -64.0;
    static const double ps = 35.0;
    static const double pr = 35.0;
    static const double slr = 8.0;
    static const double rlr = 2.0;
    static const double stmr = 18.0;
    static const double dr = 3.0;
    double lstr = stmr + dr;
    static const double ds = 3.0;
    static const double telr = 65.0;
    static const double wepl = 110.0;
    static const double qdu = 1.0;
    static const double le = 0.0;
    double bpl = (is_bursty == 1) ? 4.8 : 25.1;
    static const double a = 0.0;

    double nfo = nfor + rlr;
    double pre = pr + 10.0 * log10(1.0 + pow(10.0, ((10.0 - lstr) / 10.0))) / log10(10.0);
    double nor = rlr - 121.0 + pre + 0.008 * pow((pre - 35.0), 2.0);
    double olr = slr + rlr;
    double nos = ps - slr - ds - 100.0 + 0.004 * pow((ps - olr - ds - 14.0), 2.0);
    double no = 10.0 * log10(pow(10.0, (nc / 10.0)) + pow(10.0, (nos / 10.0)) + pow(10.0, (nor / 10.0)) +
                             pow(10.0, (nfo / 10.0)));
    double ro = 15.0 - 1.5 * (slr + no);
    PJ_LOG(3,
           (THIS_FILE,
            "nfo: %f, pre: %f, nor: %f, olr: %f, nos: %f, no: %f, ro: %f, olr: %f\n",
            nfo,
            pre,
            nor,
            olr,
            nos,
            no,
            ro,
            olr));

    double q = (qdu < 1) ? 37.0 - 15.0 * log10(1.0) / log10(10.0) : 37.0 - 15.0 * log10(qdu) / log10(10.0);
    double g = 1.07 + 0.258 * q + 0.0602 * pow(q, 2.0);
    double z = (46.0 / 30.0) - (g / 40.0);

    double y = (ro - 100.0) / 15.0 + 46.0 / 8.4 - g / 9.0;
    double lq = 15.0 * log10(1.0 + pow(10.0, (y)) + pow(10.0, (z)));
    double stmro = -10.0 * log10(pow(10.0, (-stmr / 10.0)) + (exp(-t / 4.0) * pow(10.0, (-telr / 10.0))));

    double lst = 12.0 * pow((1.0 + pow(((stmro - 13.0) / 6.0), 8.0)), (1.0 / 8.0)) -
                 28.0 * pow((1.0 + pow(((stmro + 1.0) / 19.4), 35.0)), (1.0 / 35.0)) -
                 13.0 * pow((1.0 + pow(((stmro - 3.0) / 33.0), 13.0)), (1.0 / 13.0)) + 29.0;
    double xolr = olr + 0.2 * (64.0 + no - rlr);
    double lolr = 20.0 * (pow((1.0 + pow((xolr / 8.0), 8.0)), (1.0 / 8.0)) - xolr / 8.0);
    double ls = lolr + lst + lq;
    PJ_LOG(3,
           (THIS_FILE,
            "q: %f, g: %f, z: %f, y: %f, lq: %f, stmro: %7.10f, lst: %f, xolr: %f, lolr: %f, ls: %f\n",
            q,
            g,
            z,
            y,
            lq,
            stmro,
            lst,
            xolr,
            lolr,
            ls));

    double x = (ta == 0) ? 0 : (log10(ta / 100.0)) / (log10(2.0));
    double ldd = (ta <= 100) ? 0
                             : 25.0 * (pow((1.0 + pow(x, 6.0)), (1.0 / 6.0)) -
                                       3.0 * pow((1.0 + pow((x / 3.0), 6.0)), (1.0 / 6.0)) + 2.0);
    double rle = 10.5 * (wepl + 7.0) * pow((tr + 1.0), (-0.25));
    double ldle = (ro - rle) / 2.0 + sqrt((pow((ro - rle), 2.0)) / 4.0 + 169.0);
    double terv = telr - 40.0 * log10((1.0 + t / 10.0) / (1.0 + t / 150.0)) + 6.0 * exp(-0.3 * pow(t, 2.0));
    double tervs = terv + (lst / 2.0);
    double re = (stmr < 9.0) ? 80.0 + 2.5 * (tervs - 14.0) : 80.0 + 2.5 * (terv - 14.0);
    double roe = -1.5 * (no - rlr);
    double ldte = (t < 1.0) ? 0 : ((roe - re) / 2.0 + sqrt(pow((roe - re), 2.0) / 4.0 + 100.0) - 1) * (1.0 - exp(-t));
    double ldtes = sqrt((pow(ldte, 2.0)) + (pow(lst, 2.0)));
    double ld = (stmr > 20) ? ldtes + ldle + ldd : ldte + ldle + ldd;
    PJ_LOG(3,
           (THIS_FILE,
            "x: %f, ldd: %f, rle: %f, ldle: %f, terv: %f, tervs: %f, re: %f, roe: %f, ldte: %f, ldtes: %f, ld: %f\n",
            x,
            ldd,
            rle,
            ldle,
            terv,
            tervs,
            re,
            roe,
            ldte,
            ldtes,
            ld));

    double leeff = le + (95.0 - le) * (ppl / (ppl + bpl));

    double R = ro - ls - ld - leeff + a;

    //=IF(R>100,4.5,IF(R<0,1,1+R*0.035+R*(R-60)*(100-R)*7*10^(-6)))
    if (R > 100)
        mos = 4.5;
    else
        mos = (R < 0) ? (1) : 1.0 + R * 0.035 + R * (R - 60.0) * (100.0 - R) * 7 * pow(10.0, (-6.0));

    PJ_LOG(3, (THIS_FILE, "leeff: %f, R: %f, mos: %f\n", leeff, R, mos));
    return mos;
}
#else
static double
calculate_MOS(double up_jitter, double down_jitter, double up_loss, double down_loss, double avg_rtt)
{
    if (/*avg_rtt==0 || */ up_loss == 1 || down_loss == 1)
        return 1;
    double mos = 0, R = 0;
    double avgJitterMs = (up_jitter + down_jitter) / 2;
    double effectiveLatencyMs = (avg_rtt / 1000) + (avgJitterMs * 2) + 10;
    if (effectiveLatencyMs < 160) {
        R = 93.2 - (effectiveLatencyMs / 40);
    } else {
        R = 93.2 - (effectiveLatencyMs - 120) / 10;
    }

    double packetLossPercent = (up_loss + down_loss) / 2;
    R = R - (packetLossPercent * 2.5);
    R = (R < 0) ? 0 : R;
    mos = 1 + (0.035) * R + (.000007) * R * (R - 60) * (100 - R);
    //	PJ_LOG(3,(THIS_FILE, "avgJitterMs: %f, effectiveLatencyMs: %f, packetLossPercent: %f, R: %f, mos: %3.2f\n",
    //			avgJitterMs, effectiveLatencyMs, packetLossPercent, R, mos));
    return mos;
}
#endif

static inline const char*
safe(const char* input)
{
    return input != NULL ? input : "";
}

static char*
replace_semicolon_copy(const char* str)
{
    char* result;

    const char replace_this = ';';
    const char replace_with = ',';

    asprintf(&result, "%s", str);

    char* current_pos = strchr(result, replace_this);
    while (current_pos) {
        *current_pos = replace_with;
        current_pos = strchr(current_pos, replace_this);
    }

    return result;
}

static void
do_print_output(const struct params* params,
                const char* peer_ip,
                unsigned int duration,
                double rtt,
                unsigned int down_sent,
                unsigned int down_lost,
                unsigned int down_discard_lost,
                double down_jitter,
                unsigned int down_end_system_delay,
                double down_mos,
                unsigned int down_jb_delay_cur,
                unsigned int down_jb_delay_max,
                unsigned int down_burst_lost,
                unsigned int down_random_lost,
                unsigned int down_gap_duration,
                unsigned int down_gap_density,
                unsigned int down_burst_duration,
                unsigned int down_burst_density,
                unsigned int down_burstQ,
                unsigned int up_sent,
                unsigned int up_lost,
                unsigned int up_discard_lost,
                double up_jitter,
                unsigned int up_end_system_delay,
                double up_mos,
                unsigned int up_jb_delay_cur,
                unsigned int up_jb_delay_max,
                unsigned int up_burst_lost,
                unsigned int up_random_lost,
                unsigned int up_gap_duration,
                unsigned int up_gap_density,
                unsigned int up_burst_duration,
                unsigned int up_burst_density,
                unsigned int up_burstQ,
                enum error_code error_code)
{
    // XXX: In theory these could fail. In practice the OS probably overcommits and we are never going to get OOM. The
    // structure of the code was not though to handle errors from this function, so for the time being lets ignore the
    // theoretical possibility of OOM.
    char* registrar_url = replace_semicolon_copy(safe(params->registrar_url));
    char* local_id_url = replace_semicolon_copy(safe(params->local_id_url));
    char* remote_url = replace_semicolon_copy(safe(params->remote_url));

    printf(TESTSTRING "%s" VERSIONSTRING ""
                      ";%" PRId64 // Time
                      ";%s"       // Result
                      ";%s"       // Registrar URL
                      ";%s"       // Local ID URL
                      ";%s"       // Remote URL
                      ";%s"       // peer_ip
                      ";%s"       // codec_name
                      ";%lu"      // codec_rate
                      ";%u"       // duration
                      ";%.3f"     // rtt
                      ";%u"       // down_sent
                      ";%u"       // down_lost
                      ";%u"       // down_discard_lost
                      ";%.3f"     // down_jitter
                      ";%u"       // down_end_system_delay
                      ";%.3f"     // down_mos
                      ";%u"       // down_jb_delay_cur
                      ";%u"       // down_jb_delay_max
                      ";%u"       // down_burst_lost
                      ";%u"       // down_random_lost
                      ";%u"       // down_gap_duration
                      ";%u"       // downp_gap_density
                      ";%u"       // downp_burst_duration
                      ";%u"       // downp_burst_density
                      ";%u"       // downp_burstQ
                      ";%u"       // up_sent
                      ";%u"       // up_lost
                      ";%u"       // up_discard_lost
                      ";%.3f"     // up_jitter
                      ";%u"       // up_end_system_delay
                      ";%.3f"     // up_mos
                      ";%u"       // up_jb_delay_cur
                      ";%u"       // up_jb_delay_max
                      ";%u"       // up_burst_lost
                      ";%u"       // up_random_lost
                      ";%u"       // up_gap_duration
                      ";%u"       // up_gap_density
                      ";%u"       // up_burst_duration
                      ";%u"       // up_burst_density
                      ";%u"       // up_burstQ
                      ";%d"       // error code
                      ";%s"       // error description
                      "\n",
           IPVSTRING,
           (int64_t)time(NULL),
           error_code == NO_ERROR ? "OK" : "FAIL",
           registrar_url,
           local_id_url,
           remote_url,
           peer_ip,
           safe(params->codec_name.ptr),
           params->codec_rate,
           duration,
           rtt,
           down_sent,
           down_lost,
           down_discard_lost,
           down_jitter,
           down_end_system_delay,
           down_mos,
           down_jb_delay_cur,
           down_jb_delay_max,
           down_burst_lost,
           down_random_lost,
           down_gap_duration,
           down_gap_density,
           down_burst_duration,
           down_burst_density,
           down_burstQ,
           up_sent,
           up_lost,
           up_discard_lost,
           up_jitter,
           up_end_system_delay,
           up_mos,
           up_jb_delay_cur,
           up_jb_delay_max,
           up_burst_lost,
           up_random_lost,
           up_gap_duration,
           up_gap_density,
           up_burst_duration,
           up_burst_density,
           up_burstQ,
           error_code,
           error_msgs[error_code]);

    free(remote_url);
    free(local_id_url);
    free(registrar_url);
}

static inline void
print_error_output(const struct params* params, enum error_code error_code)
{
    do_print_output(params,
                    "",
                    0,
                    0,
                    0,
                    0,
                    0,
                    0,
                    0,
                    0,
                    0,
                    0,
                    0,
                    0,
                    0,
                    0,
                    0,
                    0,
                    0,
                    0,
                    0,
                    0,
                    0,
                    0,
                    0,
                    0,
                    0,
                    0,
                    0,
                    0,
                    0,
                    0,
                    0,
                    0,
                    error_code);
}

static pj_status_t
print_output()
{
    unsigned duration = 0, up_sent = 0, down_sent = 0, down_lost = 0, up_lost = 0, down_random_lost = 0,
             up_random_lost = 0;
    double down_jitter = 0, up_jitter = 0, up_loss = 0, down_loss = 0, rtt = 0, down_mos = 1, up_mos = 1;
    unsigned up_discard_lost = 0, down_discard_lost = 0, up_burst_lost = 0, down_burst_lost = 0, down_jb_delay_cur = 0,
             up_jb_delay_cur = 0, down_jb_delay_max = 0, up_jb_delay_max = 0, down_end_system_delay = 0,
             up_end_system_delay = 0;

    pj_status_t status = PJ_SUCCESS;

    char rem_addr_buf[80];
    const char* rem_addr;
    pjmedia_transport_info tp_info;
    pjmedia_transport_info_init(&tp_info);
    pjmedia_transport_get_info(global_data.med_tp, &tp_info);
    pj_bool_t ipv6_server = PJ_FALSE;

    if (pj_sockaddr_has_addr(&tp_info.src_rtp_name)) {
        rem_addr = pj_sockaddr_print(&tp_info.src_rtp_name, rem_addr_buf, sizeof(rem_addr_buf), 3);
    } else {
        pj_ansi_snprintf(rem_addr_buf, sizeof(rem_addr_buf), "-");
        rem_addr = rem_addr_buf;
    }
    pj_str_t full_peer_ip, peer_ip;
    pj_strdup2_with_null(global_data.pool, &full_peer_ip, rem_addr);
    pj_strdup2_with_null(global_data.pool, &peer_ip, rem_addr);
    char* delim_ipv6 = (char*)"]:";
    pj_str_t port_delim_ipv6 = pj_str(delim_ipv6);
    char* sub = pj_strstr(&full_peer_ip, &port_delim_ipv6);
    if (sub == NULL) {
        char* delim_ipv4 = (char*)":";
        pj_str_t port_delim_ipv4 = pj_str(delim_ipv4);
        sub = pj_strstr(&full_peer_ip, &port_delim_ipv4);
    } else
        ipv6_server = PJ_TRUE;

    if (sub == NULL)
        peer_ip = pj_str((char*)"0.0.0.0");
    else {
        const pj_str_t s = pj_str(sub);
        pj_ssize_t l = ipv6_server ? (full_peer_ip.slen - s.slen) + 2 : (full_peer_ip.slen - s.slen) + 1;
        pj_strncpy_with_null(&peer_ip, &full_peer_ip, l);
    }

    pjsua_call_info ci;
    pjsua_call_get_info(global_data.call_id, &ci);
    duration = ci.connect_duration.sec;

    pjsua_stream_stat stream_stat;
    status = pjsua_call_get_stream_stat(global_data.call_id, global_data.med_idx, &stream_stat);
    if (status != PJ_SUCCESS) {
        print_error_output(&params, PJSUA_CALL_GET_STREAM_STATS);
        unregister();
    }

    up_sent = stream_stat.rtcp.tx.pkt;
    up_lost = stream_stat.rtcp.tx.loss;
    up_discard_lost = stream_stat.rtcp.tx.discard;
    up_jitter = stream_stat.rtcp.tx.jitter.mean / 1000.0;
    unsigned int up_burstQ = stream_stat.rtcp.tx.burQ;

    down_sent = stream_stat.rtcp.rx.pkt;
    down_lost = stream_stat.rtcp.rx.loss;
    down_discard_lost = stream_stat.rtcp.rx.discard;
    down_jitter = stream_stat.rtcp.rx.jitter.mean / 1000.0;
    unsigned int down_burstQ = stream_stat.rtcp.rx.burQ;

    PJ_LOG(3,
           (THIS_FILE,
            "peer_ip: '%s', duration: %d, up_sent: %d, up_lost: %d, up_discard_lost: %d, up_jitter: %.3f, down_sent: "
            "%d, down_lost: %d, down_discard_lost: %d, down_jitter: %.3f",
            peer_ip.ptr,
            duration,
            stream_stat.rtcp.tx.pkt,
            stream_stat.rtcp.tx.loss,
            stream_stat.rtcp.tx.discard,
            stream_stat.rtcp.tx.jitter.mean / 1000.0,
            stream_stat.rtcp.rx.pkt,
            stream_stat.rtcp.rx.loss,
            stream_stat.rtcp.rx.discard,
            stream_stat.rtcp.rx.jitter.mean / 1000.0));

    down_random_lost = stream_stat.rtcp.rx.loss_type.random;
    down_burst_lost = stream_stat.rtcp.rx.loss_type.burst;
    up_random_lost = stream_stat.rtcp.tx.loss_type.random;
    up_burst_lost = stream_stat.rtcp.tx.loss_type.burst;

    rtt = stream_stat.rtcp.rtt.mean / 1000.0;

    if (up_sent == 0 || down_sent == 0 /*|| rtt == 0*/) {
        do_print_output(&params,
                        peer_ip.ptr,
                        duration,
                        rtt,
                        down_sent,
                        down_lost,
                        down_discard_lost,
                        down_jitter,
                        down_end_system_delay,
                        down_mos,
                        down_jb_delay_cur,
                        down_jb_delay_max,
                        down_burst_lost,
                        down_random_lost,
                        0,
                        0,
                        0,
                        0,
                        down_burstQ,
                        up_sent,
                        up_lost,
                        up_discard_lost,
                        up_jitter,
                        up_end_system_delay,
                        up_mos,
                        up_jb_delay_cur,
                        up_jb_delay_max,
                        up_burst_lost,
                        up_random_lost,
                        0,
                        0,
                        0,
                        0,
                        up_burstQ,
                        SERVER_NO_RESPONSE);
    } else {

#if defined(PJMEDIA_HAS_RTCP_XR) && (PJMEDIA_HAS_RTCP_XR != 0)
        up_loss = (((double)(up_lost + up_discard_lost)) / ((double)up_sent)) * 100.0;
        down_loss = (((double)(down_lost + down_discard_lost)) / ((double)down_sent)) * 100.0;
        double ppl = down_loss;
        double t = rtt / 2;

        double ta = t + (double)down_jb_delay_cur;

        unsigned int is_bursty = down_burst_lost;
        is_bursty = 1;
        down_mos = calculate_MOS_CQ(t, ta, ppl, is_bursty);
        PJ_LOG(3,
               (THIS_FILE, "t: %f, ta: %f, ppl: %f, is_bursty: %d, down_mos_cq: %f", t, ta, ppl, is_bursty, down_mos));

        ta = t + (double)up_jb_delay_cur;
        ppl = up_loss;
        is_bursty = up_burst_lost;
        is_bursty = 1;
        up_mos = calculate_MOS_CQ(t, ta, ppl, is_bursty);

        PJ_LOG(3, (THIS_FILE, "t: %f, ta: %f, ppl: %f, is_bursty: %d, up_mos_cq: %f", t, ta, ppl, is_bursty, up_mos));

        pjmedia_rtcp_xr_stat xr_stat;
        pjmedia_stream_get_stat_xr(global_data.strm, &xr_stat);
        PJ_LOG(3,
               (THIS_FILE,
                "down_end_system_delay: %d, down_mos:%.3f, down_jb_delay_cur:%d, down_jb_delay_max:%d, "
                "down_burst_lost: %d, down_random_lost: %d",
                xr_stat.rx.voip_mtc.end_sys_delay,
                down_mos,
                xr_stat.rx.voip_mtc.jb_nom,
                xr_stat.rx.voip_mtc.jb_max,
                down_burst_lost,
                down_random_lost));

        PJ_LOG(3,
               (THIS_FILE,
                "up_end_system_delay: %d, up_mos:%.3f, up_jb_delay_cur:%d, up_jb_delay_max:%d, up_burst_lost: %d, "
                "up_random_lost: %d",
                xr_stat.tx.voip_mtc.end_sys_delay,
                up_mos,
                xr_stat.tx.voip_mtc.jb_nom,
                xr_stat.tx.voip_mtc.jb_max,
                up_burst_lost,
                up_random_lost));

        down_end_system_delay = xr_stat.rx.voip_mtc.end_sys_delay;
        down_jb_delay_cur = xr_stat.rx.voip_mtc.jb_nom;
        down_jb_delay_max = xr_stat.rx.voip_mtc.jb_max;

        up_end_system_delay = xr_stat.tx.voip_mtc.end_sys_delay;
        up_jb_delay_cur = xr_stat.tx.voip_mtc.jb_nom;
        up_jb_delay_max = xr_stat.tx.voip_mtc.jb_max;

        unsigned int down_gap_duration = xr_stat.rx.voip_mtc.gap_dur;
        unsigned int down_gap_density = xr_stat.rx.voip_mtc.gap_den;
        unsigned int down_burst_duration = xr_stat.rx.voip_mtc.burst_dur;
        unsigned int down_burst_density = xr_stat.rx.voip_mtc.burst_den;

        unsigned int up_gap_duration = xr_stat.tx.voip_mtc.gap_dur;
        unsigned int up_gap_density = xr_stat.tx.voip_mtc.gap_den;
        unsigned int up_burst_duration = xr_stat.tx.voip_mtc.burst_dur;
        unsigned int up_burst_density = xr_stat.tx.voip_mtc.burst_den;

        PJ_LOG(3,
               (THIS_FILE,
                "down_gap_duration: %u, down_gap_density:%u, down_burst_duration:%u, down_burst_density:%u",
                down_gap_duration,
                down_gap_density,
                down_burst_duration,
                down_burst_density));

        PJ_LOG(3,
               (THIS_FILE,
                "up_gap_duration: %u, up_gap_density:%u, up_burst_duration:%u, up_burst_density:%u",
                up_gap_duration,
                up_gap_density,
                up_burst_duration,
                up_burst_density));
#else
        up_loss = (up_lost / up_sent) * 100;
        down_loss = (down_lost / down_sent) * 100;
        down_mos = calculate_MOS(up_jitter, down_jitter, up_loss, down_loss, rtt);
        unsigned int down_gap_duration = 0;
        unsigned int down_gap_density = 0;
        unsigned int down_burst_duration = 0;
        unsigned int down_burst_density = 0;

        unsigned int up_gap_duration = 0;
        unsigned int up_gap_density = 0;
        unsigned int up_burst_duration = 0;
        unsigned int up_burst_density = 0;
#endif
        PJ_LOG(3, (THIS_FILE, "down_burstQ: %u", down_burstQ));
        PJ_LOG(3, (THIS_FILE, "up_burstQ: %u", up_burstQ));

        enum error_code error = NO_ERROR;
        if (down_lost > down_sent || up_lost > up_sent) {
            error = GENERIC_ERROR;
        }

        do_print_output(&params,
                        peer_ip.ptr,
                        duration,
                        rtt,
                        down_sent,
                        down_lost,
                        down_discard_lost,
                        down_jitter,
                        down_end_system_delay,
                        down_mos,
                        down_jb_delay_cur,
                        down_jb_delay_max,
                        down_burst_lost,
                        down_random_lost,
                        down_gap_duration,
                        down_gap_density,
                        down_burst_duration,
                        down_burst_density,
                        down_burstQ,
                        up_sent,
                        up_lost,
                        up_discard_lost,
                        up_jitter,
                        up_end_system_delay,
                        up_mos,
                        up_jb_delay_cur,
                        up_jb_delay_max,
                        up_burst_lost,
                        up_random_lost,
                        up_gap_duration,
                        up_gap_density,
                        up_burst_duration,
                        up_burst_density,
                        up_burstQ,
                        error);
    }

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
    pjmedia_codec_mgr_find_codecs_by_id(codec_mgr, &codec_id, &count, codec_info, NULL);
    for (i = 0; i < count; ++i) {
        pjmedia_codec_param codec_param;
        pjmedia_codec_mgr_get_default_param(codec_mgr, codec_info[i], &codec_param);
        codec_param.setting.plc = PJ_FALSE;
        pjmedia_codec_mgr_set_default_param(codec_mgr, codec_info[i], &codec_param);
    }
}

/* Callback called by the library when call's media state has changed */
static void
make_call()
{
    pj_status_t status;
    unsigned i;

    if (params.disable_plc)
        disable_plc();
    pjsua_codec_info pj_codec[PJMEDIA_CODEC_MGR_MAX_CODECS];
    unsigned count = PJMEDIA_CODEC_MGR_MAX_CODECS;
    status = pjsua_enum_codecs(pj_codec, &count);
    if (status != PJ_SUCCESS) {
        print_error_output(&params, PJSUA_ENUM_CODECS);
        unregister();
    }

    int val = PJ_FALSE;
    status = pjmedia_endpt_set_flag(pjsua_get_pjmedia_endpt(), PJMEDIA_ENDPT_HAS_TELEPHONE_EVENT_FLAG, &val);
    if (status != PJ_SUCCESS) {
        print_error_output(&params, PJMEDIA_ENDPT_SET_FLAG);
        unregister();
    }

    pjmedia_codec_mgr* codec_mgr;
    codec_mgr = pjmedia_endpt_get_codec_mgr(pjsua_get_pjmedia_endpt());

    for (i = 0; i < count; ++i) {
        if (pj_stristr(&pj_codec[i].codec_id, &params.codec_name) == NULL) {
            status = pjmedia_codec_mgr_set_codec_priority(codec_mgr, &pj_codec[i].codec_id, 0);
            if (status != PJ_SUCCESS) {
                print_error_output(&params, PJMEDIA_CODEC_MGR);
            }
        } else {
            const char* delim = "/";
            char* pch;
            pch = strtok(pj_codec[i].codec_id.ptr, delim);
            if (pch != NULL) {
                pch = strtok(NULL, delim);
                if (pch != NULL && verify_number_format(pch) == PJ_TRUE) {
                    params.codec_rate = atoi(pch);
                }
            }
        }
    }

    pj_str_t uri = pj_str((char*)params.remote_url);

    pjsua_msg_data msg_data;
    if (params.no_register) {
        pjsua_msg_data_init(&msg_data);
        pjsip_proxy_authorization_hdr* hdr = pjsip_proxy_authorization_hdr_create(global_data.pool);
        hdr->scheme = pj_str((char*)"digest");

        pj_strdup_with_null(global_data.pool, &hdr->credential.digest.username, &params.digest_username);
        pj_strdup_with_null(global_data.pool, &hdr->credential.digest.realm, &params.ims_realm);

        pj_strdup2_with_null(global_data.pool, &hdr->credential.digest.uri, params.registrar_url);
        hdr->credential.digest.algorithm = pj_str((char*)"md5");
        pj_list_push_back(&msg_data.hdr_list, hdr);
    }
    status = pjsua_call_make_call(
            global_data.acc_id, &uri, NULL, NULL, !params.no_register ? NULL : &msg_data, &global_data.call_id);
    if (status != PJ_SUCCESS) {
        print_error_output(&params, PJSUA_CALL_MAKE_CALL);
        unregister();
    }
}

/* Callback called by the library when call's state has changed */
static void
on_reg_state2(pjsua_acc_id acc_id, pjsua_reg_info* info)
{
    pjsua_acc_info acc_info;
    pj_status_t status = pjsua_acc_get_info(acc_id, &acc_info);
    if (!global_data.exiting) {
        if (status == PJ_SUCCESS) {
            PJ_LOG(3,
                   (THIS_FILE,
                    "Account %d Registration state=%.*s",
                    acc_id,
                    (int)acc_info.status_text.slen,
                    acc_info.status_text.ptr));
            if (PJSIP_IS_STATUS_IN_CLASS(acc_info.status, 200)) {
                const pj_str_t* via_addr;
                pjsip_via_hdr* via;
                struct pjsip_regc_cbparam* param = info->cbparam;
                via = param->rdata->msg_info.via;
                if (via->recvd_param.slen != 0)
                    via_addr = &via->recvd_param;
                else
                    via_addr = &via->sent_by.host;

                global_data.cfg.rtp_cfg.public_addr = *via_addr;
                PJ_LOG(3,
                       (THIS_FILE,
                        "New IP: %.*s",
                        (int)global_data.cfg.rtp_cfg.public_addr.slen,
                        global_data.cfg.rtp_cfg.public_addr.ptr));
                PJ_LOG(3,
                       (THIS_FILE,
                        "use_srtp: %d, use_signalling: %d",
                        global_data.cfg.use_srtp,
                        global_data.cfg.srtp_secure_signaling));
                PJ_LOG(5, (THIS_FILE, "username0: %s", global_data.cfg.cred_info[0].username));
                pjsua_acc_modify(acc_id, &global_data.cfg);
                global_data.regc = info->regc;
                /////////////////////////////////////////////

                make_call();
            } else if (!global_data.exiting) {
                print_error_output(&params, REGISTRATION_FAILED);
                clean_exit();
            }
        } else {
            PJ_LOG(3,
                   (THIS_FILE,
                    "Account %d Fail Registration state=%.*s",
                    acc_id,
                    (int)acc_info.status_text.slen,
                    acc_info.status_text.ptr));
        }
    } else {
        clean_exit();
    }
}

static void
endcall_callback(void* user_data)
{
    (void)user_data;
    pjsua_call_hangup_all();
    state = ENDING_CALL;
}

/* Callback called by the library when call's state has changed */
static void
on_call_state(pjsua_call_id call_id, pjsip_event* e)
{
    PJ_UNUSED_ARG(e);
    pjsua_call_info ci;
    pjsua_call_get_info(call_id, &ci);
    PJ_LOG(3, (THIS_FILE, "Call %d state=%.*s", call_id, (int)ci.state_text.slen, ci.state_text.ptr));

    if (ci.state == PJSIP_INV_STATE_CONFIRMED) {
        pjsua_schedule_timer2(endcall_callback, NULL, params.duration * 1000);
    }

    if (ci.state == PJSIP_INV_STATE_DISCONNECTED) {
        if (state == ENDING_CALL) {
            state = ENDED_CALL;
            // I have to call it here since pjsua will destroy the call information before pjsua_handle_events() returns
            print_output();
        } else if (!global_data.exiting) {
            print_error_output(&params, PJSUA_CALL_TSX_ERROR);
            unregister();
        }
    }
}

/* Callback called by the library when call's media state has changed */
static void
on_call_media_state(pjsua_call_id call_id)
{
    pjsua_call_info ci;

    pj_status_t status = pjsua_call_get_info(call_id, &ci);
    if (status != PJ_SUCCESS) {
        print_error_output(&params, PJSUA_CALL_GET_INFO);
        unregister();
    }
    PJ_LOG(3, (THIS_FILE, "on_call_media_state - Call %d state=%d", call_id, (int)ci.media_status));

    if (ci.media_status == PJSUA_CALL_MEDIA_ACTIVE) {
        // When media is active, connect call to sound device.
        status = pjsua_conf_connect(ci.conf_slot, 0);
        if (status != PJ_SUCCESS) {
            print_error_output(&params, PJSUA_CONF_CONNECT);
            unregister();
        }
        status = pjsua_conf_connect(0, ci.conf_slot);
        if (status != PJ_SUCCESS) {
            print_error_output(&params, PJSUA_CONF_CONNECT);
            unregister();
        }
    } else if (ci.media_status == PJSUA_CALL_MEDIA_ERROR) {
        print_error_output(&params, PJSUA_CALL_MEDIA_STATE_ERROR);
        unregister();
    }
}

static void
on_stream_created(pjsua_call_id call_id, pjmedia_stream* strm, unsigned stream_idx, pjmedia_port** p_port)
{
    PJ_UNUSED_ARG(call_id);
    PJ_UNUSED_ARG(p_port);
    global_data.med_idx = stream_idx;
    global_data.strm = strm;
}

/*
 * This callback is called when media transport needs to be created.
 */
static pjmedia_transport*
on_create_media_transport(pjsua_call_id call_id, unsigned media_idx, pjmedia_transport* base_tp, unsigned flags)
{
    pj_status_t status;

    /* Create the adapter */
    status = pjmedia_tp_adapter_create(
            pjsua_get_pjmedia_endpt(), NULL, base_tp, (flags & PJSUA_MED_TP_CLOSE_MEMBER), &global_data.med_tp);
    if (status != PJ_SUCCESS) {
        PJ_PERROR(1, (THIS_FILE, status, "Error creating adapter"));
        return NULL;
    }

    PJ_LOG(3, (THIS_FILE, "Media transport is created for call %d media %d", call_id, media_idx));

    return global_data.med_tp;
}

static int
init_pjsua()
{
    int ret = -1;

    pjsua_config cfg;
    pjsua_config_default(&cfg);
    cfg.cb.on_call_media_state = &on_call_media_state;
    cfg.cb.on_call_state = &on_call_state;
    cfg.cb.on_reg_state2 = &on_reg_state2;
    cfg.cb.on_stream_created = &on_stream_created;
    cfg.cb.on_create_media_transport = &on_create_media_transport;
    cfg.thread_cnt = 0;
    cfg.user_agent = pj_str((char*)DEFAULT_USER_AGENT);

    pjsua_media_config media_cfg;
    pjsua_media_config_default(&media_cfg);
    media_cfg.no_vad = PJ_TRUE;
    media_cfg.clock_rate = 8000;
    media_cfg.jb_max = 100;
    media_cfg.thread_cnt = 0;
    media_cfg.has_ioqueue = PJ_FALSE;

    if (pjsua_init(&cfg, NULL, &media_cfg) != PJ_SUCCESS) {
        goto error0;
    }

    ret = 0;

error0:
    return ret;
}

static void
add_credentials(pjsua_acc_config* cfg)
{
    cfg->cred_count = 1;

    pjsip_cred_info* cred_info = &cfg->cred_info[0];
    cred_info->realm = params.ims_realm;
    cred_info->scheme = pj_str((char*)"digest");
    cred_info->username = params.digest_username;
    cred_info->data_type = PJSIP_CRED_DATA_PLAIN_PASSWD;
    cred_info->data = params.account_passwd;
}

static void
configure_rtp(pjsua_transport_config* cfg, uint16_t port)
{
    cfg->port = port;
    cfg->port_range = 0;

    /* pjsip dscp type enum does not support DSCP EF (Expedited forwarding / high
     * priority) so we can not simply set cfg->qos_type using a pre-existing EF
     * enum.
     */
    cfg->qos_params.flags = PJ_QOS_PARAM_HAS_DSCP;
    cfg->qos_params.dscp_val = params.voice_media_dscp;

    static int on = 1;
    cfg->sockopt_params.cnt = 1;
    cfg->sockopt_params.options[0].level = SOL_SOCKET;
    cfg->sockopt_params.options[0].optlen = sizeof(on);
    cfg->sockopt_params.options[0].optname = PJ_SO_REUSEADDR;
    cfg->sockopt_params.options[0].optval = &on;
}

static void
configure_registrar(pjsua_acc_config* cfg)
{
    cfg->register_on_acc_add = !params.no_register;
    cfg->ka_interval = 0;
    cfg->reg_timeout = IMS_MIN_EXPIRES;

    global_data.cfg.id = pj_str((char*)params.local_id_url);

    global_data.cfg.reg_uri = pj_str((char*)params.registrar_url);

    PJ_LOG(4, (THIS_FILE, "reg uri: %.*s", (int)global_data.cfg.reg_uri.slen, global_data.cfg.reg_uri.ptr));
}

static int
create_transport(pjsua_transport_id* transport_id)
{
    int ret = -1;
    int on = 1;

    pjsua_transport_config cfg;
    pjsua_transport_config_default(&cfg);

    cfg.port = params.local_sip_port;
    cfg.port_range = 0;

    cfg.sockopt_params.cnt = 1;
    cfg.sockopt_params.options[0].level = SOL_SOCKET;
    cfg.sockopt_params.options[0].optlen = sizeof(on);
    cfg.sockopt_params.options[0].optname = SO_REUSEADDR;
    cfg.sockopt_params.options[0].optval = &on;

    pjsip_transport_type_e transport_type;
    pj_qos_params* qos_params_ptr = &(cfg.qos_params);
    if (params.sip_tls) {
        transport_type = PJSIP_TRANSPORT_TLS;

        if (params.verify_ca_cert) {
            cfg.tls_setting.verify_server = PJ_TRUE;

            if (params.ca_list_file.ptr) {
                cfg.tls_setting.ca_list_file = params.ca_list_file;
            }

            if (params.cert_file.ptr) {
                cfg.tls_setting.cert_file = params.cert_file;
            }
        }

        cfg.tls_setting.sockopt_params.cnt = 1;
        cfg.tls_setting.sockopt_params.options[0].level = SOL_SOCKET;
        cfg.tls_setting.sockopt_params.options[0].optlen = sizeof(on);
        cfg.tls_setting.sockopt_params.options[0].optname = SO_REUSEADDR;
        cfg.tls_setting.sockopt_params.options[0].optval = &on;
        qos_params_ptr = &(cfg.tls_setting.qos_params);
    } else if (params.sip_ipv6) {
        transport_type = PJSIP_TRANSPORT_UDP6;
    } else {
        transport_type = PJSIP_TRANSPORT_UDP;
    }

    qos_params_ptr->flags = PJ_QOS_PARAM_HAS_DSCP;
    qos_params_ptr->dscp_val = params.sip_dscp;

    if (pjsua_transport_create(transport_type, &cfg, transport_id) != PJ_SUCCESS) {
        goto error0;
    }

    ret = 0;

error0:
    return ret;
}

static int
create_account()
{
    int ret = -1;

    pjsua_acc_config_default(&global_data.cfg);

    configure_registrar(&global_data.cfg);

    add_credentials(&global_data.cfg);

    configure_rtp(&global_data.cfg.rtp_cfg, params.rtp_port);

    if (params.sip_ipv6)
        global_data.cfg.ipv6_media_use = PJSUA_IPV6_ENABLED;
    if (params.sip_tls) {
        global_data.cfg.use_srtp = PJMEDIA_SRTP_MANDATORY;

        if (params.verify_ca_cert) {
            if (params.ca_list_file.ptr) {
                global_data.cfg.rtp_cfg.tls_setting.ca_list_file = params.ca_list_file;
            }

            if (params.cert_file.ptr) {
                global_data.cfg.rtp_cfg.tls_setting.cert_file = params.cert_file;
            }
        }

        if (params.enable_mediasec) {
            global_data.cfg.use_first_hop_security_neg = PJ_TRUE;
            global_data.cfg.use_srtp_mediasec = PJ_TRUE;
        }
    }

    if (create_transport(&global_data.cfg.transport_id) != 0) {
        goto error0;
    }

    if (pjsua_acc_add(&global_data.cfg, PJ_TRUE, &global_data.acc_id) != PJ_SUCCESS) {
        goto error1;
    }
    PJ_LOG(3,
           (THIS_FILE, "Added registered account %d with priority %d", global_data.acc_id, global_data.cfg.priority));

    ret = 0;

error1:
error0:
    return ret;
}

static void
timeout_callback(void* user_data)
{
    (void)user_data;
    state = TIMED_OUT;
}

static int
handle_call()
{
    int ret = -1;

    if (pjsua_schedule_timer2(timeout_callback, NULL, (params.duration + CLIENT_TIMEOUT_SECS) * 1000) != PJ_SUCCESS) {
        goto error;
    }

    for (;;) {
        int count = pjsua_handle_events(INT_MAX);

        if (count == 0) {
            // This is a bug (at least in the docs), but pjproject 2.7.1 can return zero here without reaching the
            // timeout.
            continue;
        } else if (count < 0) {
            goto error;
        }

        if (state == TIMED_OUT) {
            print_error_output(&params, CLIENT_TIMEOUT);
            break;
        } else if (state == ENDED_CALL) {
            PJ_LOG(3, (THIS_FILE, "Ended the call.."));
            if (pj_log_get_level() >= 3) {
                pj_status_t status = pjsua_call_dump(global_data.call_id, PJ_TRUE, info_buf, sizeof(info_buf), "  ");
                if (status != PJ_SUCCESS) {
                    strncpy(info_buf, "Could not retrieve the call dump", sizeof(info_buf));
                    info_buf[sizeof(info_buf) - 1] = 0;
                }

                PJ_LOG(3, (THIS_FILE, "%s", info_buf));
            }

            break;
        }
    }

    ret = 0;

error:
    return ret;
}

static int
full_unregister()
{
    int ret = -1;

    unregister();

    state = UNREGISTERING;

    if (pjsua_schedule_timer2(timeout_callback, NULL, UNREGISTER_TIMEOUT) != PJ_SUCCESS) {
        goto error;
    }

    for (;;) {
        int count = pjsua_handle_events(INT_MAX);

        if (count == 0) {
            // This is a bug (at least in the docs), but pjproject 2.7.1 can return zero here without reaching the
            // timeout.
            continue;
        } else if (count < 0) {
            goto error;
        }

        if (state == UNREGISTERED || state == TIMED_OUT) {
            break;
        }
    }

    ret = 0;

error:
    return ret;
}

int
main(int argc, char* argv[])
{
    int ret = EXIT_FAILURE;

    // We are not supposed to call any pjproject function before pjsua_create(). But if we don't pjsua_create() itself
    // prints to stdout.
    pj_log_set_level(0);

    pj_status_t status = pjsua_create();
    if (status != PJ_SUCCESS) {
        print_error_output(&params, PJSUA_CREATE);
        goto error0;
    }

    global_data.pool = pjsua_pool_create("params", 1000, 1000);
    if (global_data.pool == NULL) {
        print_error_output(&params, PJPOOL_CREATE);
        goto error1;
    }

    status = init_options(argc, argv, global_data.pool);
    if (status != PJ_SUCCESS) {
        print_error_output(&params, INVALID_ARGUMENT);
        goto error2;
    }

    state = ON_CALL;

    pj_log_set_level(params.log_level);

    if (init_pjsua() != 0) {
        print_error_output(&params, PJSUA_INIT);
        goto error3;
    }

    pjsua_set_null_snd_dev();

    status = pjsua_start();
    if (status != PJ_SUCCESS) {
        print_error_output(&params, PJSUA_START);
        goto error4;
    }

    if (create_account() != 0) {
        print_error_output(&params, PJSUA_ACC_ADD);
        goto error5;
    }

    if (!global_data.cfg.register_on_acc_add)
        make_call();

    if (handle_call() != 0) {
        // We lack a proper way to pass the exact error, and I don't think the current error codes are specially
        // meaningful, so let's just report GENERIC_ERROR
        print_error_output(&params, GENERIC_ERROR);
        goto error6;
    }

    ret = EXIT_SUCCESS;

error6:
    full_unregister();
error5:
error4:
error3:
error2:
error1:
error0:

    exit(ret);
}
