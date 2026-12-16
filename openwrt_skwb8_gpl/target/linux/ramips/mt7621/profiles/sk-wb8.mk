#
# Copyright (C) 2015 OpenWrt.org
#
# This is free software, licensed under the GNU General Public License v2.
# See /LICENSE for more information.
#

define Profile/SK-WB8
	NAME:=SamKnows Whitebox 8 Profile
	PACKAGES:=\
		kmod-usb-core kmod-usb3 \
		kmod-ledtrig-usbdev kmod-mt76
endef

define Profile/SK-WB8/Description
	Package set optimized for the SamKnows Whitebox 8
endef
$(eval $(call Profile,SK-WB8))
