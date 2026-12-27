#include <lwc/arraylist.h>

#include <stdio.h>

struct device {
	const char* name;
};

#define LWC_TEMPLATE LWC_ARRAYLIST(device_list, struct device)
#include <lwc/template.h>

int main(void) {
	device_list devices;
	struct device* items[4];
	struct device led = { .name = "led" };
	struct device fan = { .name = "fan" };
	struct device sensor = { .name = "sensor" };
	struct device motor = { .name = "motor" };
	struct device* device;

	device_list_init(&devices, items, 4);
	device_list_add_last(&devices, &led);
	device_list_add_last(&devices, &sensor);
	device_list_add_last(&devices, &motor);
	device_list_insert_at(&devices, 1, &fan);

	/* Remove the fan in order, then restore it at the same index. */
	device = device_list_remove_at(&devices, 1);
	printf("after remove_at: %s\n", device_list_get_at(&devices, 1)->name);
	device_list_insert_at(&devices, 1, device);

	/* Removing the fan in constant time moves the motor into its slot. */
	device_list_swap_remove_at(&devices, 1);
	printf("after swap_remove_at: %s\n", device_list_get_at(&devices, 1)->name);

	LWC_FOREACH(device_list, &devices, device) {
		printf("%s\n", device->name);
	}

	return 0;
}
