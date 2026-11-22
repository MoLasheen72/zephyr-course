#include <zephyr/kernel.h>

int main(void)
{
	while (1) {
		printk("Hello World! %s\n", CONFIG_BOARD);
		k_msleep(1000);
	}
	return 0;
}