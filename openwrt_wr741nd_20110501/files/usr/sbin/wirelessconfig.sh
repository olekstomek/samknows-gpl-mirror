#!/bin/sh

MAC=`ifconfig -a | grep "br-lan " | sed -e 's/.*HWaddr //g'`

echo "
config wifi-device  radio0
        option type     mac80211
        #option channel  11
	option channel  1-14
        option country  DE
        option macaddr  $MAC
        option hwmode   11ng
        option htmode   HT20
        list ht_capab   SHORT-GI-40
        list ht_capab   DSSS_CCK-40
        #option disabled 1

config wifi-iface
        option device   radio0
        option network  lan
        option mode     sta
        option ssid     WR741ND-OpenWrt
        option encryption none
" > /etc/config/wireless

