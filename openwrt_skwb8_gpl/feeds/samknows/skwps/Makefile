include $(TOPDIR)/rules.mk

PKG_NAME:=skwps
PKG_VERSION:=1.0
PKG_RELEASE:=1

PKG_MAINTAINER:=Cristian Morales Vega <cristian@samknows.com>

PKG_SOURCE_PROTO:=git
PKG_SOURCE_URL:=bitbucket_script:SamKnows/wps.git
PKG_SOURCE_SUBDIR:=$(PKG_NAME)-$(PKG_VERSION)
PKG_SOURCE_VERSION:=v1.0
PKG_SOURCE:=$(PKG_NAME)-$(PKG_VERSION)-$(PKG_SOURCE_VERSION).tar.gz

PKG_BUILD_PARALLEL:=1

include $(INCLUDE_DIR)/uclibc++.mk
include $(INCLUDE_DIR)/package.mk

define Package/skwps
  SECTION:=net
  CATEGORY:=Network
  TITLE:=wps
  URL:=https://bitbucket.org/SamKnows/wps.git
  DEPENDS:=$(CXX_DEPENDS) wpa-supplicant
endef

define Package/skwps/install
	$(INSTALL_DIR) $(1)/usr/bin
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/build/native_default/wps $(1)/usr/bin/skwps
endef

$(eval $(call BuildPackage,skwps))
