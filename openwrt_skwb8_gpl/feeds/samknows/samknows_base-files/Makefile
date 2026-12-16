include $(TOPDIR)/rules.mk

PKG_NAME:=samknows_base-files
PKG_VERSION:=1.0
PKG_RELEASE:=1

include $(INCLUDE_DIR)/package.mk

define Package/samknows_base-files
  SECTION:=samknows
  CATEGORY:=SamKnows
  TITLE:=SamKnows base-files
endef

define Build/Prepare
	mkdir -p $(PKG_BUILD_DIR)
	$(CP) ./src/* $(PKG_BUILD_DIR)/
endef

define Build/Compile
endef

define Package/samknows_base-files/install
	cp -Rp $(PKG_BUILD_DIR)/etc/ $(1)
	cp -Rp $(PKG_BUILD_DIR)/usr/ $(1)
endef

$(eval $(call BuildPackage,samknows_base-files))
