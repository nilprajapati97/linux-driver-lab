# Linux driver lab

How much of a device driver can you test before the board arrives? This lab shares the same temperature conversion and counter logic between a host test and three Linux kernel modules. The character device works without a physical sensor.

| Module | Interface | Design decision |
| --- | --- | --- |
| [pulse.c](pulse.c) | /dev/lab-pulse | A mutex serializes writers. The ioctl takes a snapshot before copying to userspace. |
| [thermometer.c](thermometer.c) | temperature in sysfs | Keep bus errors distinct from legitimate negative temperatures. |
| [edges.c](edges.c) | events in sysfs | Count rising IRQs in per-device storage. Managed cleanup releases the IRQ before freeing its counter. |

## Reproduce the host test

On Linux with a C compiler, Linux userspace headers and Make, run from the repository root.

```sh
make test
# PASS: five temperature vectors and counter bounds
```

[check.c](check.c) exercises zero, positive and negative values, half-step rounding and saturation. For example, 0xfff0 becomes −1 in signed 12-bit units, or −62.5 millidegrees Celsius. The exported integer rounds to −63. The test does not simulate the bus or IRQ controller.

## Exercise the character device

Use a disposable development VM with matching Linux headers, module loading enabled and no other clients of this demo. Target API is Linux 6.8. The optional check clears the demo counter.

```sh
make test
make modules
sudo insmod ./pulse.ko
sudo ./check /dev/lab-pulse
sudo rmmod pulse
```

Expected second result is `PASS: ioctl, rejection, write and reset`. Try a second writer and explain why the individual operations remain atomic while the test sequence can fail.

## Connect a board

These device tree fragments use lab-only compatible strings. Replace the controller labels, address and line with verified schematic values. Use one driver per device. For a production TMP102, prefer the upstream hwmon driver.

```dts
&i2c1 {
    status = "okay";
    temperature-sensor@48 {
        compatible = "lab,tmp102-normal";
        reg = <0x48>;
    };
};

/ {
    edge-counter {
        compatible = "lab,edge-counter";
        event-gpios = <&gpio1 7 0>;
    };
};
```

With both modules loaded, read the bound I²C device's temperature attribute and the platform device's events attribute. Compare against a reference thermometer and a known pulse train. This example assumes normal 12-bit mode and continuous conversion. IRQ counts can differ from physical transitions due to bounce or coalescing.

## Yocto integration

[meta-pulse](meta-pulse) extends the existing QEMU BSP with a module recipe and a minimal image. Start in an initialized Poky Scarthgap build shell, set MACHINE to qemux86-64 and run the following with the checkout path adjusted.

```sh
bitbake-layers add-layer /path/to/linux-driver-lab/meta-pulse
bitbake pulse-image
runqemu qemux86-64 pulse-image nographic
```

Check for /dev/lab-pulse and write one plus sign with `printf + > /dev/lab-pulse`. The image includes the pulse module. The host check executable is not installed. Board-specific I²C and GPIO validation requires a separate target. The Yocto recipe is an integration example awaiting a full image build.

[Build workflow](https://github.com/nilprajapati97/linux-driver-lab/actions) · [Anil Prajapati](https://github.com/nilprajapati97)
