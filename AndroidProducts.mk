# The product name must start with "lineage_": the build only turns on its board and Soong configuration for such names. The
# file keeps our own name through the <product>:<path> form.
PRODUCT_MAKEFILES := \
    lineage_barq_x86_64:$(LOCAL_DIR)/barq_x86_64.mk

COMMON_LUNCH_CHOICES := \
    lineage_barq_x86_64-userdebug
