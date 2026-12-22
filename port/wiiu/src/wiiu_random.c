/*
WIIU_RANDOM.C

The random pool (wiiu_random.h): BLAKE2b over a 64-byte state. Every
source goes in as (label, length, bytes) hashed with the state before it,
so no source can undo another, and bytes come out of a hash of the state
that also moves the state on.
*/

#include <string.h>

#include "monocypher.h"

#include "wiiu_random.h"

void wiiu_random_pool_start(struct wiiu_random_pool *pool)
{
	memset(pool, 0, sizeof(*pool));
}

void wiiu_random_pool_mix(struct wiiu_random_pool *pool, int source, const void *data, unsigned long size)
{
	crypto_blake2b_ctx context;
	unsigned char head[5];

	head[0] = (unsigned char)source;
	head[1] = (unsigned char)(size >> 24);
	head[2] = (unsigned char)(size >> 16);
	head[3] = (unsigned char)(size >> 8);
	head[4] = (unsigned char)size;
	crypto_blake2b_init(&context, sizeof(pool->state));
	crypto_blake2b_update(&context, pool->state, sizeof(pool->state));
	crypto_blake2b_update(&context, head, sizeof(head));
	if (size)
		crypto_blake2b_update(&context, (const uint8_t *)data, size);
	crypto_blake2b_final(&context, pool->state);
}

void wiiu_random_pool_seed(struct wiiu_random_pool *pool, const unsigned char *file, unsigned long size)
{
	if (!file || !size)
		return;
	if (size > WIIU_RANDOM_SEED_FILE_SIZE)
		size = WIIU_RANDOM_SEED_FILE_SIZE;
	wiiu_random_pool_mix(pool, WIIU_RANDOM_SOURCE_SEED, file, size < WIIU_RANDOM_SEED_SIZE ? size : WIIU_RANDOM_SEED_SIZE);
	if (size == WIIU_RANDOM_SEED_FILE_SIZE && file[WIIU_RANDOM_SEED_SIZE] == 1)
		pool->seeded = 1;
}

void wiiu_random_pool_input(struct wiiu_random_pool *pool, int channel, const void *sample, unsigned long size,
	unsigned long long tick)
{
	unsigned char digest[16];
	unsigned char when[8];
	int index;

	if (channel < 0 || channel >= (int)(sizeof(pool->last_input) / sizeof(pool->last_input[0])) || !size)
		return;
	crypto_blake2b(digest, sizeof(digest), (const uint8_t *)sample, size);
	/* (the same sample again tells the pool nothing: left out and not
	counted) */
	if (!memcmp(digest, pool->last_input[channel], sizeof(digest)))
		return;
	memcpy(pool->last_input[channel], digest, sizeof(digest));
	for (index = 0; index < 8; index++)
		when[index] = (unsigned char)(tick >> (8 * index));
	wiiu_random_pool_mix(pool, WIIU_RANDOM_SOURCE_INPUT, sample, size);
	wiiu_random_pool_mix(pool, WIIU_RANDOM_SOURCE_INPUT, when, sizeof(when));
	if (pool->input_samples < 0xFFFFFFFFUL)
		pool->input_samples++;
}

int wiiu_random_pool_good(const struct wiiu_random_pool *pool)
{
	return pool->seeded || pool->input_samples >= WIIU_RANDOM_INPUT_SAMPLES;
}

void wiiu_random_pool_save(struct wiiu_random_pool *pool, unsigned char *file)
{
	static const char label[] = "next start's seed";
	crypto_blake2b_ctx context;

	crypto_blake2b_init(&context, WIIU_RANDOM_SEED_SIZE);
	crypto_blake2b_update(&context, pool->state, sizeof(pool->state));
	crypto_blake2b_update(&context, (const uint8_t *)label, sizeof(label));
	crypto_blake2b_final(&context, file);
	file[WIIU_RANDOM_SEED_SIZE] = (unsigned char)(wiiu_random_pool_good(pool) ? 1 : 0);
	/* (and the state moves on, so the seed says nothing of what comes
	next) */
	wiiu_random_pool_mix(pool, WIIU_RANDOM_SOURCE_SEED, label, sizeof(label));
}

void wiiu_random_pool_bytes(struct wiiu_random_pool *pool, void *buffer, unsigned long size, unsigned long long tick)
{
	unsigned char *cursor = (unsigned char *)buffer;

	while (size)
	{
		crypto_blake2b_ctx context;
		unsigned char block[64];
		unsigned char request[16];
		unsigned long take = size < 32 ? size : 32;
		int index;

		for (index = 0; index < 8; index++)
		{
			request[index] = (unsigned char)(pool->counter >> (8 * index));
			request[8 + index] = (unsigned char)(tick >> (8 * index));
		}
		pool->counter++;
		crypto_blake2b_init(&context, sizeof(block));
		crypto_blake2b_update(&context, pool->state, sizeof(pool->state));
		crypto_blake2b_update(&context, request, sizeof(request));
		crypto_blake2b_final(&context, block);
		/* the first half out, the second into the next state */
		memcpy(cursor, block, take);
		wiiu_random_pool_mix(pool, WIIU_RANDOM_SOURCE_REQUEST, block + 32, 32);
		crypto_wipe(block, sizeof(block));
		cursor += take;
		size -= take;
	}
}
