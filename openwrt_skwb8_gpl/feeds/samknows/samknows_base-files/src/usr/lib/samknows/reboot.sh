#!/bin/sh

# Get uptime in seconds
UPTIME=$(cat /proc/uptime | cut -f1 -d.)
if [ $? -ne 0 ]; then
	# If it can't be retrieved reboot
	reboot -f
fi

# Reboot if we have been running for more than a week
if [ ${UPTIME} -gt 604800 ]; then
	reboot -f
fi
