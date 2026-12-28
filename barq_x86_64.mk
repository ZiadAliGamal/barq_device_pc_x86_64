# Barq OS for x86_64 PCs (Intel and AMD): the base's PC product with Barq's name, look and defaults on top.
#
#   source build/envsetup.sh && lunch lineage_barq_x86_64-cp2a-userdebug && m systemimage
#
# Everything about hardware comes from device/pc/pc_x86_64, so its fixes reach Barq OS with a sync. Our own
# changes to it are patches (patches/, apply_barq_patches.sh), and our settings are the lines below.
BARQ_DEVICE_DIR := device/barq/barq_x86_64
BARQ_UI_DIR := vendor/barq/ui

# First: it starts with pc_login.mk, which has to come before every other product makefile.
$(call inherit-product, device/pc/pc_x86_64/lineage_pc_x86_64.mk)

# The look of Barq OS: overlays, boot animation, branding.
$(call inherit-product, $(BARQ_UI_DIR)/barq_ui.mk)

# ARM apps: BARQ_ARM_BRIDGE picks the translator (bridge/README.md).
$(call inherit-product, $(BARQ_DEVICE_DIR)/bridge/bridge.mk)

PRODUCT_NAME := lineage_barq_x86_64
# Upstream's board: BoardConfig.mk, out/target/product/pc_x86_64 and the ISO tools all go by this name.
PRODUCT_DEVICE := pc_x86_64
PRODUCT_BRAND := Barq
PRODUCT_MANUFACTURER := BarqOS
PRODUCT_MODEL := Barq PC

BARQ_VERSION ?= $(strip $(file < vendor/barq/ui/VERSION))
PRODUCT_PRODUCT_PROPERTIES += \
    ro.barq.version=$(BARQ_VERSION) \
    ro.barq.build.date=$(shell date -u +%Y%m%d)

# Whose updates this system takes: the certificate of the Secure Boot key, when the build script put it here (packages/apps/PcInstaller,
# installd/src/server.c).
BARQ_UPDATE_KEY := $(wildcard $(BARQ_DEVICE_DIR)/keys/pc-update-key.der)
ifneq ($(BARQ_UPDATE_KEY),)
PRODUCT_COPY_FILES += $(BARQ_UPDATE_KEY):$(TARGET_COPY_OUT_SYSTEM_EXT)/etc/pc-update-key.der
endif

# The base draws the live log instead of the boot animation (bootlog/, on unless this is 0). Barq OS shows its
# animation; Settings > System > Boot log brings the log back, and the logs are saved either way.
PRODUCT_SYSTEM_EXT_PROPERTIES += persist.sys.pc.bootlog=0

# The desktop, Settings and Files are compiled ahead of time in full, as SystemUI is. Otherwise
# Android runs them half interpreted after every install and update, until it has watched them for a while.
PRODUCT_DEXPREOPT_SPEED_APPS += \
    Launcher3QuickStep \
    PcFiles \
    Settings
