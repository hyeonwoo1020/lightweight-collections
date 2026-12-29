#include <lwc/rangeset.h>

#include <stdint.h>
#include <stdio.h>

#define LWC_TEMPLATE LWC_RANGESET(packet_set, unsigned int)
#include <lwc/template.h>

int main(void) {
	packet_set received = LWC_RANGESET_TMPL_INITIALIZER;
	packet_set_range ranges[2];
	const packet_set_range* range;
	const uint32_t bitmap[] = { 0x3ef };

	if(!packet_set_init(&received, ranges, 2, 0, 9))
		return 1;

	/* The first ten bits mark every packet except packet 4. */
	if(!packet_set_insert_bitmap(&received, 0, bitmap, 10))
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
