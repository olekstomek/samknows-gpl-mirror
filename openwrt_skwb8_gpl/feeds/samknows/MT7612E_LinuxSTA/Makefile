include $(TOPDIR)/rules.mk

PKG_NAME:=MT7612E_LinuxSTA
PKG_VERSION:=301102
PKG_RELEASE=1

PKG_SOURCE_URL:=bitbucket_script:SamKnows/MT7612E_LinuxSTA.git
PKG_SOURCE_PROTO:=git
PKG_SOURCE_SUBDIR:=$(PKG_NAME)-$(PKG_VERSION)
PKG_SOURCE_VERSION:=54d3ff21253dc4e543576fb4b5168caf6d2d2422
PKG_SOURCE:=$(PKG_NAME)-$(PKG_VERSION)-$(PKG_SOURCE_VERSION).tar.xz

PKG_BUILD_PARALLEL:=0

include $(INCLUDE_DIR)/kernel.mk
include $(INCLUDE_DIR)/package.mk

define KernelPackage/MT7612E_LinuxSTA
  SECTION:=kernel
  TITLE:=Mediatek MT76x2 802.11ac device driver
  FILES:=$(PKG_BUILD_DIR)/DPA/os/linux/mt7662e_sta.ko
  AUTOLOAD:=$(call AutoLoad,91,mt7662e_sta)
endef

define Build/Compile
	cd "$(PKG_BUILD_DIR)/DPA/"; \
	$(MAKE) CROSS_COMPILE="$(TARGET_CROSS)" \
	LINUX_SRC="$(LINUX_DIR)" \
	ARCH="$(LINUX_KARCH)" \
	MYCFLAGS='-DCONFIG_RT_FIRST_CARD=7602 -DCONFIG_RT_FIRST_IF_RF_OFFSET=262144 -DCONFIG_RT_FIRST_CARD_EEPROM=\"flash\" -DCONFIG_RT_SECOND_CARD=7612 -DCONFIG_RT_SECOND_IF_RF_OFFSET=294912 -DCONFIG_RT_SECOND_CARD_EEPROM=\"flash\" -Wno-unused-variable -Wno-declaration-after-statement -Wno-return-type'
endef

define KernelPackage/MT7612E_LinuxSTA/install
	$(INSTALL_DIR) $(1)/etc/wireless/mt7602e/
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/DPA/RT2860STA.dat $(1)/etc/wireless/mt7602e/mt7602e.dat

	$(INSTALL_DIR) $(1)/etc/wireless/mt7612e/
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/DPA/RT2860STA.dat $(1)/etc/wireless/mt7612e/mt7612e.dat
	sed -i 's/WirelessMode=9/WirelessMode=14/' $(1)/etc/wireless/mt7612e/mt7612e.dat
endef

$(eval $(call KernelPackage,MT7612E_LinuxSTA))
