#include <lwc/bitmap.h>

#include <stdio.h>

#define LWC_TEMPLATE LWC_BITMAP(channel_flags, 10)
#include <lwc/template.h>

int main(void) {
	channel_flags active = LWC_BITMAP_TMPL_INITIALIZER;
	channel_flags saved;

	if(!channel_flags_set(&active, 0))
		return 1;

	if(!channel_flags_set(&active, 9))
		return 1;

	saved = active;
	if(!channel_flags_unset(&active, 9))
		return 1;

	printf("Active channels: %zu of %zu\n", channel_flags_get_count(&active),
			channel_flags_get_capacity(&active));
	printf("Channel 9 is %s now and %s in the saved copy.\n",
			channel_flags_test(&active, 9) ? "on" : "off",
			channel_flags_test(&saved, 9) ? "on" : "off");
	return 0;
}
