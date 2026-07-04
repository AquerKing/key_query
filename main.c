#include "core.h"

#include "devices.h"
#include "work.h"

int main()
{
	timer0_init();
	gpio_init();
	enable_irq();
	reset_devices();
	
	while (1)
	{
		work(system_ticks);
	}

	return 0;
}