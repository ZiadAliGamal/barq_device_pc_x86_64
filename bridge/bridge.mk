# ARM apps on Intel and AMD. BARQ_ARM_BRIDGE (environment or make):
#
#   digitalis  (default) arm64 through Digitalis, the open source Berberis backend (Apache-2.0). An ISO made with it
#              can be shared. setup_bridge.sh fetches the bundle that its makers built for Android 17.
#   none       no translator: only apps with x86_64 code, or with no native code, install.
#   local      arm64 through Google's libndk_translation and 32-bit ARM through Intel Houdini, from files the
#              builder already has. Proprietary: an ISO made with it stays on the builder's own computers.
#
# system_server and SystemUI are x86_64 code in every mode: ART unloads the native bridge in system_server.
BARQ_ARM_BRIDGE ?= digitalis
BARQ_DIGITALIS_DIR ?= vendor/digitalis/prebuilts

ifeq ($(filter none digitalis local,$(BARQ_ARM_BRIDGE)),)
$(error BARQ_ARM_BRIDGE is "$(BARQ_ARM_BRIDGE)"; use none, digitalis or local)
endif

ifeq ($(BARQ_ARM_BRIDGE),digitalis)
  ifneq ($(wildcard vendor/pc-ndk-local/ndk_translation.mk),)
    $(error BARQ_ARM_BRIDGE=digitalis, but vendor/pc-ndk-local is in the tree and device/pc inherits it: move it away)
  endif
  ifeq ($(wildcard $(BARQ_DIGITALIS_DIR)/digitalis-prebuilts.mk),)
    $(error BARQ_ARM_BRIDGE=digitalis needs $(BARQ_DIGITALIS_DIR)/digitalis-prebuilts.mk (bridge/README.md))
  endif
  $(call inherit-product, $(BARQ_DIGITALIS_DIR)/digitalis-prebuilts.mk)
endif

ifeq ($(BARQ_ARM_BRIDGE),local)
  # device/pc/pc_x86_64/device.mk inherits this makefile by itself when it exists.
  ifeq ($(wildcard vendor/pc-ndk-local/ndk_translation.mk),)
    $(error BARQ_ARM_BRIDGE=local needs vendor/pc-ndk-local/ndk_translation.mk (bridge/README.md))
  endif
endif

ifeq ($(BARQ_ARM_BRIDGE),none)
  ifneq ($(wildcard vendor/pc-ndk-local/ndk_translation.mk),)
    $(error vendor/pc-ndk-local is in the tree and device/pc inherits it. Set BARQ_ARM_BRIDGE=local, or move it away)
  endif
endif

PRODUCT_PRODUCT_PROPERTIES += ro.barq.arm_bridge=$(BARQ_ARM_BRIDGE)
