#include <lwc/stringpool.h>

#include <stdio.h>

int main(void) {
	struct lwc_stringpool pool;
	struct lwc_avltree buckets[3];
	char topic[] = "temperature";
	const char* writer;
	const char* reader;

	if(!lwc_stringpool_init(&pool, buckets, 3))
		return 1;

	writer = lwc_stringpool_intern(&pool, topic);
	if(writer == NULL)
		return 1;

	reader = lwc_stringpool_intern(&pool, "temperature");
	if(reader == NULL) {
		lwc_stringpool_release(&pool, writer);
		return 1;
	}

	printf("Shared topic pointer: %s\n", writer == reader ? "yes" : "no");
	lwc_stringpool_release(&pool, writer);
	printf("Reader still uses %s\n", reader);
	lwc_stringpool_release(&pool, reader);
	printf("Remaining topics: %zu\n", lwc_stringpool_get_count(&pool));
	return 0;
}
