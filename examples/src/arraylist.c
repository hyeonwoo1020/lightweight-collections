#include <lwc/arraylist.h>

#include <stdio.h>

#define LWC_TEMPLATE LWC_ARRAYLIST(int_list, int)
#include <lwc/template.h>

static void examples_int(void) {
	int_list list;
	int items[3];
	int removed;
	int value;

	int_list_init(&list, items, 3);
	int_list_add_last(&list, 10);
	int_list_add_last(&list, 30);
	int_list_insert_at(&list, 1, 20);

	/* Removing 20 shifts 30 into the same slot. */
	if(!int_list_remove_at(&list, 1, &removed))
		return;

	printf("Removed %d\n", removed);
	if(int_list_get_at(&list, 1, &value))
		printf("Now at index 1: %d\n", value);
}

struct device {
	const char* name;
};

#define LWC_TEMPLATE LWC_ARRAYLIST(device_list, struct device*)
#include <lwc/template.h>

static void examples_struct_pointer(void) {
	device_list devices;
	struct device* items[4];
	struct device led = { .name = "led" };
	struct device fan = { .name = "fan" };
	struct device sensor = { .name = "sensor" };
	struct device motor = { .name = "motor" };
	struct device* removed;
	struct device* device;
	struct device** slot;

	device_list_init(&devices, items, 4);
	device_list_add_last(&devices, &led);
	device_list_add_last(&devices, &sensor);
	device_list_add_last(&devices, &motor);
	device_list_insert_at(&devices, 1, &fan);

	/* Remove the fan in order, then restore it at the same index. */
	if(!device_list_remove_at(&devices, 1, &removed))
		return;

	if(device_list_get_at(&devices, 1, &device) && device != NULL)
		printf("after remove_at: %s\n", device->name);

	device_list_insert_at(&devices, 1, removed);

	/* Removing the fan in constant time moves the motor into its slot. */
	device_list_swap_remove_at(&devices, 1, NULL);
	if(device_list_get_at(&devices, 1, &device) && device != NULL)
		printf("after swap_remove_at: %s\n", device->name);

	LWC_FOREACH(device_list, &devices, slot) {
		printf("%s\n", (*slot)->name);
	}
}

int main(void) {
	examples_int();
	examples_struct_pointer();

	return 0;
}
