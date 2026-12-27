ifneq ($(KERNELRELEASE),)
obj-m := pulse.o thermometer.o edges.o
else
KDIR ?= /lib/modules/$(shell uname -r)/build
.PHONY: test modules clean
test: check
	./check
check: check.c lab.h
	$(CC) -std=c11 -Wall -Wextra -Werror check.c -o check
modules:
	$(MAKE) -C $(KDIR) M=$(CURDIR) modules
modules_install:
	$(MAKE) -C $(KDIR) M=$(CURDIR) modules_install
clean:
	$(RM) check
	$(MAKE) -C $(KDIR) M=$(CURDIR) clean
endif
