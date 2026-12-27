require recipes-core/images/core-image-minimal.bb
SUMMARY = "Minimal QEMU image with a virtual pulse counter"
IMAGE_INSTALL:append = " kernel-module-pulse"
