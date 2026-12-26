# SPDX-License-Identifier: GPL-2.0-only

include $(TOPDIR)/rules.mk

PKG_NAME:=ckb01-heartbeat
PKG_RELEASE:=1
PKG_LICENSE:=GPL-2.0-only

include $(INCLUDE_DIR)/package.mk

define Package/ckb01-heartbeat
  SECTION:=net
  CATEGORY:=Network
  TITLE:=OPPO CKB01 SDX55 SysDaemon heartbeat
  DEPENDS:=@TARGET_qualcommax_ipq807x +kmod-mhi-net +kmod-mhi-pci-generic
endef

define Package/ckb01-heartbeat/description
 Exchange bidirectional SysDaemon heartbeats over IP_SW0 with the
 embedded modem to keep the access point running.
endef

define Build/Prepare
	mkdir -p $(PKG_BUILD_DIR)
	$(CP) ./src/* $(PKG_BUILD_DIR)/
endef

define Build/Compile
	$(TARGET_CC) $(TARGET_CFLAGS) $(TARGET_CPPFLAGS) $(TARGET_LDFLAGS) \
		-o $(PKG_BUILD_DIR)/ckb01-hb $(PKG_BUILD_DIR)/ckb01-hb.c
endef

define Package/ckb01-heartbeat/install
	$(INSTALL_DIR) $(1)/usr/sbin $(1)/etc/init.d $(1)/etc/uci-defaults
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/ckb01-hb $(1)/usr/sbin/ckb01-hb
	$(INSTALL_BIN) ./files/ckb01-hb.init $(1)/etc/init.d/ckb01-heartbeat
	$(INSTALL_BIN) ./files/ckb01-defaults $(1)/etc/uci-defaults/98-ckb01-heartbeat
endef

$(eval $(call BuildPackage,ckb01-heartbeat))
