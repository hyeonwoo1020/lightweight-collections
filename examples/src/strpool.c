#include <lwc/strpool.h>

#include <stdio.h>

int main(void) {
	struct lwc_strpool pool;
	struct lwc_avltree buckets[3];
	char topic[] = "temperature";
	const char* writer;
	const char* reader;

	if(!lwc_strpool_init(&pool, buckets, 3))
		return 1;

	writer = lwc_strpool_intern(&pool, topic);
	if(writer == NULL)
		return 1;

	reader = lwc_strpool_intern(&pool, "temperature");
	if(reader == NULL) {
		lwc_strpool_release(&pool, writer);
		return 1;
	}

	printf("Shared topic pointer: %s\n", writer == reader ? "yes" : "no");
	lwc_strpool_release(&pool, writer);
	printf("Reader still uses %s\n", reader);
	lwc_strpool_release(&pool, reader);
	printf("Remaining topics: %zu\n", lwc_strpool_get_count(&pool));
	return 0;
}
