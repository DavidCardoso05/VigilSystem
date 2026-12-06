# Cross-compiles the module against the kernel tree built by Buildroot.
# Override with: make BUILDROOT=/other/path
BUILDROOT ?= $(HOME)/buildroot/buildroot-2026.08
KDIR      ?= $(BUILDROOT)/output/build/linux-custom
CROSS     ?= $(BUILDROOT)/output/host/bin/aarch64-linux-

obj-m += vigil_pwm.o

all:
	$(MAKE) -C $(KDIR) ARCH=arm64 CROSS_COMPILE=$(CROSS) M=$(CURDIR) modules

clean:
	$(MAKE) -C $(KDIR) ARCH=arm64 CROSS_COMPILE=$(CROSS) M=$(CURDIR) clean