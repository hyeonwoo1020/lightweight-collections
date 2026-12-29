#include <lwc/rangeset.h>

#include <stdio.h>

#define LWC_TEMPLATE LWC_RANGESET(packet_set, unsigned int)
#include <lwc/template.h>

int main(void) {
	packet_set received = LWC_RANGESET_TMPL_INITIALIZER;
	packet_set_range ranges[2];
	const packet_set_range* range;

	if(!packet_set_init(&received, ranges, 2, 0, 9))
		return 1;

	if(!packet_set_insert_range(&received, 5, 9))
		return 1;

	if(!packet_set_insert_range(&received, 0, 3))
		return 1;

	LWC_FOREACH(packet_set, &received, range) {
		printf("Received packets %u through %u\n", range->first, range->last);
	}

	/* Packet 4 joins [0, 3] and [5, 9] without needing a third slot. */
	if(!packet_set_insert(&received, 4))
		return 1;

	if(!packet_set_is_complete(&received))
		return 1;

	puts("All packets received.");
	return 0;
}
