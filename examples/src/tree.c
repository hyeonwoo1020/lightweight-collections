#include <lwc/tree.h>

#include <stdio.h>

struct device {
	const char* name;
	struct lwc_tree_node node;
};

#define LWC_TEMPLATE LWC_TREE(device_tree, struct device, node)
#include <lwc/template.h>

int main(void) {
	device_tree tree;
	device_tree_iter iter;
	struct device board = { .name = "board" };
	struct device i2c = { .name = "i2c" };
	struct device sensor = { .name = "sensor" };
	struct device spi = { .name = "spi" };
	struct device flash = { .name = "flash" };
	struct device* device;

	device_tree_init(&tree);
	if(!device_tree_set_root(&tree, &board))
		return 1;

	if(!device_tree_add_last_child(&tree, &board, &i2c))
		return 1;

	if(!device_tree_add_last_child(&tree, &i2c, &sensor))
		return 1;

	if(!device_tree_insert_after(&tree, &i2c, &spi))
		return 1;

	if(!device_tree_add_last_child(&tree, &spi, &flash))
		return 1;

	/* Start each bus before its devices. */
	LWC_FOREACH(device_tree, &tree, device) {
		printf("Start %s\n", device->name);
	}

	/* Stop and detach each device before its parent. */
	device_tree_get_postorder_iter(&tree, &iter);
	while((device = device_tree_iter_next(&iter)) != NULL) {
		printf("Stop %s\n", device->name);
		device_tree_detach(&tree, device);
	}

	return 0;
}
