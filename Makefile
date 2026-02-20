obj-m += memory_manager.o
KDIR := /lib/modules/$(shell uname -r)/build
all:
        $(MAKE) -C $(KDIR) M=$(PWD) modules
clean:
        $(MAKE) -C $(KDIR) M=$(PWD) cleanobj-m += memory_manager.o
