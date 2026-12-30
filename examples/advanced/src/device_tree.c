/* Move an I2C hub and its sensor together before starting the board. */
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
	struct device board = { .name = "Board" };
	struct device i2c0 = { .name = "I2C0" };
	struct device i2c1 = { .name = "I2C1" };
	struct device hub = { .name = "Hub" };
	struct device sensor = { .name = "Sensor" };
	struct device spi = { .name = "SPI" };
	struct device flash = { .name = "Flash" };
	struct device* device;
	struct device* parent;

	device_tree_init(&tree);
	if(!device_tree_set_root(&tree, &board))
		return 1;

	if(!device_tree_add_last_child(&tree, &board, &i2c0))
		return 1;

	if(!device_tree_add_last_child(&tree, &board, &i2c1))
		return 1;

	if(!device_tree_add_last_child(&tree, &board, &spi))
		return 1;

	if(!device_tree_add_last_child(&tree, &i2c0, &hub))
		return 1;

	if(!device_tree_add_last_child(&tree, &hub, &sensor))
		return 1;

	if(!device_tree_add_last_child(&tree, &spi, &flash))
		return 1;

	/* Detaching the hub preserves its child links. Reattach it without reinitializing it. */
	device_tree_detach(&tree, &hub);
	if(!device_tree_add_last_child(&tree, &i2c1, &hub))
		return 1;

	printf("Moved from I2C0 to I2C1:");
	device_tree_get_subtree_iter(&hub, LWC_TREE_PREORDER, &iter);
	while((device = device_tree_iter_next(&iter)) != NULL) {
		printf(" %s", device->name);
	}

	printf("\n");

	/* Preorder starts each bus before the devices that depend on it. */
	LWC_FOREACH(device_tree, &tree, device) {
		parent = device_tree_get_parent(device);
		if(parent == NULL) {
			printf("Start %s\n", device->name);
		} else {
			printf("Start %s on %s\n", device->name, parent->name);
		}
	}

	/* Postorder permits detaching the current device after all its children. */
	device_tree_get_postorder_iter(&tree, &iter);
	while((device = device_tree_iter_next(&iter)) != NULL) {
		printf("Stop %s\n", device->name);
		device_tree_detach(&tree, device);
	}

	return 0;
}
