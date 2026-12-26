#include <lwc/avltree.h>

#include <stdio.h>

struct tier {
	unsigned int minimum;
	const char* name;
	struct lwc_avltree_node node;
};

#define LWC_TEMPLATE LWC_AVLTREE(tier_tree, struct tier, node, LWC_KEY_UINT(minimum))
#include <lwc/template.h>

int main(void) {
	tier_tree tiers;
	struct tier bronze = { .minimum = 0, .name = "Bronze" };
	struct tier silver = { .minimum = 100, .name = "Silver" };
	struct tier gold = { .minimum = 200, .name = "Gold" };
	unsigned int score = 150;
	struct tier* current;
	struct tier* next;

	tier_tree_init(&tiers);
	tier_tree_insert(&tiers, &bronze);
	tier_tree_insert(&tiers, &silver);
	tier_tree_insert(&tiers, &gold);

	/* Find the highest threshold reached and the first one still ahead. */
	current = tier_tree_find_less_equal(&tiers, score);
	next = tier_tree_find_greater(&tiers, score);
	if(current != NULL)
		printf("%u points qualify for %s.\n", score, current->name);

	if(next != NULL)
		printf("%u more points to reach %s.\n", next->minimum - score, next->name);

	return 0;
}
