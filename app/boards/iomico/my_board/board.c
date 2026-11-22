#include <zephyr/init.h>
#include <zephyr/kernel.h>

static int my_board_init(void)
{
	/* Put board-specific startup code here,
	 * for example enabling a power rail or setting a pin.
	 */
	return 0;
}

SYS_INIT(my_board_init, PRE_KERNEL_1, CONFIG_KERNEL_INIT_PRIORITY_DEFAULT);