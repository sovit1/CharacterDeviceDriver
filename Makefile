obj-m := pcd.o

KDIR := /lib/modules/$(shell uname -r)/build
PWD := $(CURDIR)

default:
	$(MAKE) -C $(KDIR) M=$(PWD) modules

install:
	$(MAKE) -C $(KDIR) M=$(PWD) Modules_install

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) clean

