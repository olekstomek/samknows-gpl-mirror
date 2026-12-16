#!/bin/sh

. /etc/unit_specific

sksetupled() {
	cat $UNIT_LED/max_brightness > $UNIT_LED/brightness
}

skledon() {
	printf default-on > $UNIT_LED/trigger
}
                        
skledactivity() {
	printf timer > $UNIT_LED/trigger
	echo 100 > $UNIT_LED/delay_off
	echo 100 > $UNIT_LED/delay_on
}
                                                
skleddelay() {
	echo timer > $UNIT_LED/trigger
	echo 250 > $UNIT_LED/delay_off
	echo 250 > $UNIT_LED/delay_on
}

sksetupled

# Set QSS LED flashing
skledactivity

# Sleep randomly
sleep $(($RANDOM % 60))
 
# Setup time
REMOTENOW=$(curl -m 20 -s 'http://ntp.samknows.com/?tz=UTC&fmt=new')
if [ $? -eq 0 ]; then
   TZ=UTC date -s "$REMOTENOW"
   logger -s -p 6 -t 'pm' "setup.sh (Info) Time synced successfully, time is now $(date)"
fi

# Check time
NOW=$(date +%s)
if [ $NOW -lt 1206316800 ]; then
   logger -s -p 6 -t 'pm' "setup.sh (Error) Time is clearly wrong ($(date))"
fi

/usr/lib/samknows/listmacaddresses.sh > /tmp/macaddresses.txt
mac=$(cat /tmp/macaddresses.txt)

mkdir -p /tmp/samknows
http_code=$(curl -m 20 -o /tmp/samknows/dcs -w '%{http_code}' "https://dcs.samknows.com/dcs?mac=${mac}&model=${UNIT_MODEL}" 2>/dev/null)
ecode=$?
if [ "${ecode}" = "0" ] && [ "${http_code}" -eq "200" ]; then
        DCSSERVER=$(cat /tmp/samknows/dcs);
	# Run the DCS client
	dcsclient https://"$DCSSERVER" -a
	RET=$?
	if [ $RET -eq 0 ]; then
		logger -s -p 6 -t 'pm' "setup.sh (Info) Unit Activation Successfull with DCS ${DCSSERVER}"
		skledon
		exit 0

	else
		logger -s -p 6 -t 'pm' "setup.sh (Info) Unit Activation Fail with DCS ${DCSSERVER}"
		skleddelay
		exit 1
	fi
else
	logger -s -p 6 -t 'pm' "setup.sh (Info) Unit doesn't know the DCSSERVER to activate with"
	skleddelay
        exit 2
fi
