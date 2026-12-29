#include <lwc/strintern.h>

#include <stdio.h>

int main(void) {
	struct lwc_strintern table;
	struct lwc_avltree buckets[3];
	char topic[] = "temperature";
	const char* writer;
	const char* reader;

	if(!lwc_strintern_init(&table, buckets, 3))
		return 1;

	writer = lwc_strintern_acquire(&table, topic);
	if(writer == NULL)
		return 1;

	reader = lwc_strintern_acquire(&table, "temperature");
	if(reader == NULL) {
		lwc_strintern_release(&table, writer);
		return 1;
	}

	printf("Shared topic pointer: %s\n", writer == reader ? "yes" : "no");
	lwc_strintern_release(&table, writer);
	printf("Reader still uses %s\n", reader);
	lwc_strintern_release(&table, reader);
	printf("Remaining topics: %zu\n", lwc_strintern_get_count(&table));
	return 0;
}
