#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include "lab.h"

int main(int argc, char **argv)
{
    assert(temperature_mc(0x19, 0x00) == 25000);
    assert(temperature_mc(0xff, 0xf0) == -63);
    assert(temperature_mc(0x00, 0x10) == 63);
    assert(temperature_mc(0xe7, 0x00) == -25000);
    assert(temperature_mc(0, 0) == 0);
    assert(increment(0) == 1 && increment(UINT_MAX) == UINT_MAX);
    puts("PASS: five temperature vectors and counter bounds");
    if (argc == 1)
        return 0;
    if (argc != 2)
        return 2;
    int fd = open(argv[1], O_RDWR);
    if (fd < 0) {
        perror(argv[1]);
        return 1;
    }
    __u32 count;
    assert(ioctl(fd, LAB_CLEAR) == 0);
    assert(write(fd, "x", 1) == -1 && errno == EINVAL);
    assert(write(fd, "+", 1) == 1);
    assert(ioctl(fd, LAB_GET, &count) == 0 && count == 1);
    assert(ioctl(fd, LAB_CLEAR) == 0);
    assert(ioctl(fd, LAB_GET, &count) == 0 && count == 0);
    close(fd);
    puts("PASS: ioctl, rejection, write and reset");
}
