/*
The console's random pool on the host (port/wiiu/src/wiiu_random.c): what
it gives depends on every source mixed in, two consoles with the same
clock and jitter never share bytes, and a pool is good (long-lived keys
may be made) only with a seed a good pool saved or enough controller
samples that differ.
*/

#include <stdio.h>
#include <string.h>

#include "../src/wiiu_random.h"

static int failures;

#define CHECK(condition) do { if (!(condition)) { failures++; \
	fprintf(stderr, "random_pool_test: line %d: %s\n", __LINE__, #condition); } } while (0)

/* a first start's pool: no seed, the device's values, and the same clock
and jitter every time */
static void first_start(struct wiiu_random_pool *pool, const char *serial)
{
	static const unsigned char clock[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };
	int sample;

	wiiu_random_pool_start(pool);
	wiiu_random_pool_seed(pool, NULL, 0);
	wiiu_random_pool_mix(pool, WIIU_RANDOM_SOURCE_DEVICE, serial, (unsigned long)strlen(serial));
	wiiu_random_pool_mix(pool, WIIU_RANDOM_SOURCE_CLOCK, clock, sizeof(clock));
	for (sample = 0; sample < 256; sample++)
		wiiu_random_pool_mix(pool, WIIU_RANDOM_SOURCE_JITTER, clock, sizeof(clock));
}

int main(void)
{
	struct wiiu_random_pool a, b;
	unsigned char out_a[48], out_b[48], more[48];
	unsigned char seed[WIIU_RANDOM_SEED_FILE_SIZE], seed_b[WIIU_RANDOM_SEED_FILE_SIZE];
	unsigned char sample[32];
	int index;

	/* the same console, clock and jitter: the same bytes (nothing hidden
	goes in), and never the same bytes twice from one pool */
	first_start(&a, "FW400000001");
	first_start(&b, "FW400000001");
	wiiu_random_pool_bytes(&a, out_a, sizeof(out_a), 9);
	wiiu_random_pool_bytes(&b, out_b, sizeof(out_b), 9);
	CHECK(!memcmp(out_a, out_b, sizeof(out_a)));
	wiiu_random_pool_bytes(&a, more, sizeof(more), 9);
	CHECK(memcmp(out_a, more, sizeof(more)));
	CHECK(memcmp(out_a, out_a + 16, 16));
	/* another console, all else the same: other bytes */
	first_start(&a, "FW400000001");
	first_start(&b, "FW400000002");
	wiiu_random_pool_bytes(&a, out_a, sizeof(out_a), 9);
	wiiu_random_pool_bytes(&b, out_b, sizeof(out_b), 9);
	CHECK(memcmp(out_a, out_b, sizeof(out_a)));
	/* the same bytes under another label, or split otherwise: another pool */
	wiiu_random_pool_start(&a);
	wiiu_random_pool_start(&b);
	wiiu_random_pool_mix(&a, WIIU_RANDOM_SOURCE_DEVICE, "abcd", 4);
	wiiu_random_pool_mix(&b, WIIU_RANDOM_SOURCE_CLOCK, "abcd", 4);
	CHECK(memcmp(a.state, b.state, sizeof(a.state)));
	wiiu_random_pool_start(&b);
	wiiu_random_pool_mix(&b, WIIU_RANDOM_SOURCE_DEVICE, "ab", 2);
	wiiu_random_pool_mix(&b, WIIU_RANDOM_SOURCE_DEVICE, "cd", 2);
	CHECK(memcmp(a.state, b.state, sizeof(a.state)));

	/* a first start is not good; the same sample over and over does not
	make it so; samples that differ do */
	first_start(&a, "FW400000001");
	CHECK(!wiiu_random_pool_good(&a));
	memset(sample, 0, sizeof(sample));
	for (index = 0; index < 1000; index++)
		wiiu_random_pool_input(&a, 0, sample, sizeof(sample), (unsigned long long)index);
	CHECK(a.input_samples == 1);
	CHECK(!wiiu_random_pool_good(&a));
	for (index = 0; index < WIIU_RANDOM_INPUT_SAMPLES - 2; index++)
	{
		sample[0] = (unsigned char)(index + 1);
		wiiu_random_pool_input(&a, 0, sample, sizeof(sample), (unsigned long long)index);
	}
	CHECK(!wiiu_random_pool_good(&a));
	/* (a channel out of range is left out) */
	wiiu_random_pool_input(&a, 8, "x", 1, 0);
	wiiu_random_pool_input(&a, -1, "x", 1, 0);
	CHECK(!wiiu_random_pool_good(&a));
	wiiu_random_pool_input(&a, 4, "x", 1, 0);
	CHECK(wiiu_random_pool_good(&a));
	/* the samples changed what the pool gives */
	first_start(&b, "FW400000001");
	wiiu_random_pool_bytes(&a, out_a, sizeof(out_a), 9);
	wiiu_random_pool_bytes(&b, out_b, sizeof(out_b), 9);
	CHECK(memcmp(out_a, out_b, sizeof(out_a)));

	/* the seed a pool saves: marked good only by a good pool, never the
	pool's state, and the pool moves on after it */
	first_start(&b, "FW400000001");
	memcpy(more, b.state, sizeof(more));
	wiiu_random_pool_save(&b, seed_b);
	CHECK(seed_b[WIIU_RANDOM_SEED_SIZE] == 0);
	CHECK(memcmp(seed_b, more, sizeof(more)));
	CHECK(memcmp(b.state, more, sizeof(more)));
	wiiu_random_pool_save(&a, seed);
	CHECK(seed[WIIU_RANDOM_SEED_SIZE] == 1);
	/* the next start: good at once with the good pool's seed, not with the
	other's, nor with an older start's 64 bytes or a file cut short */
	wiiu_random_pool_start(&a);
	wiiu_random_pool_seed(&a, seed, sizeof(seed));
	CHECK(wiiu_random_pool_good(&a));
	wiiu_random_pool_start(&b);
	wiiu_random_pool_seed(&b, seed_b, sizeof(seed_b));
	CHECK(!wiiu_random_pool_good(&b));
	wiiu_random_pool_start(&b);
	wiiu_random_pool_seed(&b, seed, WIIU_RANDOM_SEED_SIZE);
	CHECK(!wiiu_random_pool_good(&b));
	wiiu_random_pool_start(&b);
	wiiu_random_pool_seed(&b, seed, 10);
	CHECK(!wiiu_random_pool_good(&b));
	/* (and the seed is in the pool either way) */
	wiiu_random_pool_start(&a);
	CHECK(memcmp(a.state, b.state, sizeof(a.state)));

	if (failures)
	{
		fprintf(stderr, "random_pool_test: %d failed\n", failures);
		return 1;
	}
	printf("random_pool_test: ok\n");
	return 0;
}
