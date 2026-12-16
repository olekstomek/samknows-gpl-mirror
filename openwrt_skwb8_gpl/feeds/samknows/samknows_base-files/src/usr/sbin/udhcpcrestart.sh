#!/bin/sh

## IPv4
GW=$(ip -4 route list to default | head -n 1 | sed 's/.* via \([^ ]*\) .*/\1/')
if [ "$GW" != "" ]; then
	echo "default GW = $GW"
else
	echo "Asking udhcpc to renew lease"
	ubus call network.interface notify_proto '{ "action": 2, "signal": 16, "interface": "wan" }'
	exit 0
fi	

res=$(ping -c 1 -q ${GW} | grep "packets received" | sed -n 's/.* packets transmitted, *\(.*\) packets received.*/\1/p');

if [ "$res" != "1" ]; then
	echo "GW $GW is not reachable cnt = $res"
	echo "Asking udhcpc to renew lease"
	ubus call network.interface notify_proto '{ "action": 2, "signal": 16, "interface": "wan" }'
else
	echo "GW $GW is reachable"
fi

## IPv6
GW=$(ip -6 route list to default | head -n 1 | sed 's/.* via \([^ ]*\) .*/\1/')
if [ "$GW" != "" ]; then
	echo "default GW = $GW"
else
	echo "Asking odhcp6c to renew lease"
	ubus call network.interface notify_proto '{ "action": 2, "signal": 16, "interface": "wan6" }'
	exit 0
fi	

res=$(ping -c 1 -q ${GW} | grep "packets received" | sed -n 's/.* packets transmitted, *\(.*\) packets received.*/\1/p');

if [ "$res" != "1" ]; then
	echo "GW $GW is not reachable cnt = $res"
	echo "Asking odhcp6c to renew lease"
	ubus call network.interface notify_proto '{ "action": 2, "signal": 16, "interface": "wan6" }'
else
	echo "GW $GW is reachable"
fi
