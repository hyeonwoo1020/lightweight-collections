#include <lwc/avltree.h>

#include <stdio.h>

struct tier {
	unsigned int minimum;
	const char* name;
	struct lwc_avltree_node node;
};

#define LWC_TEMPLATE LWC_AVLTREE(tier_tree, struct tier, node, LWC_KEY_UINT_ASC(minimum))
#include <lwc/template.h>

static void example_ascending(void) {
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
}

#define LWC_TEMPLATE LWC_AVLTREE(descending_tier_tree, struct tier, node, LWC_KEY_UINT_DESC(minimum))
#include <lwc/template.h>

static void example_descending(void) {
	descending_tier_tree ranked_tiers;
	struct tier bronze = { .minimum = 0, .name = "Bronze" };
	struct tier silver = { .minimum = 100, .name = "Silver" };
	struct tier gold = { .minimum = 200, .name = "Gold" };
	unsigned int score = 150;
	struct tier* current;
	struct tier* tier;

	descending_tier_tree_init(&ranked_tiers);
	descending_tier_tree_insert(&ranked_tiers, &bronze);
	descending_tier_tree_insert(&ranked_tiers, &silver);
	descending_tier_tree_insert(&ranked_tiers, &gold);

	/* The first threshold at or below the score is now the current tier. */
	current = descending_tier_tree_find_greater_equal(&ranked_tiers, score);
	printf("Tiers in descending order\n");
	LWC_FOREACH(descending_tier_tree, &ranked_tiers, tier) {
		printf("%s (%u points)%s\n", tier->name, tier->minimum, tier == current ? " <- current" : "");
	}
}

int main(void) {
	example_ascending();
	example_descending();

	return 0;
}
