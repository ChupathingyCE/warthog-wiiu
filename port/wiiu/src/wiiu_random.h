/*
WIIU_RANDOM.H

The pool the console's random numbers come from (wiiu_net.c's
posix_random_bytes). Cafe OS gives an application no random number source,
so the pool is filled from several that do not depend on each other:

- the seed kept on the SD card from earlier starts,
- values of this console alone (its serial number, its network adapters'
  addresses), so that two consoles never share a pool,
- the clock and the timing jitter across thread switches,
- the controllers: each sample that differs from the last (the GamePad's
  motion sensors change with every sample), and when it came.

Each is mixed in under its own label with BLAKE2b. The pool is "good" once
it holds a seed that was saved by a good pool, or enough controller
samples: long-lived keys wait for that (posix_user_secret), and the first
start's keys are then never made from the clock alone.

Plain C over Monocypher, built on the host too (port/wiiu/tests).
*/

#ifndef __WIIU_RANDOM_H
#define __WIIU_RANDOM_H

/* the controller samples that make a pool with no saved seed good */
#define WIIU_RANDOM_INPUT_SAMPLES 64
/* the seed's file: the seed, then one byte: 1 if a good pool saved it */
#define WIIU_RANDOM_SEED_SIZE 64
#define WIIU_RANDOM_SEED_FILE_SIZE (WIIU_RANDOM_SEED_SIZE + 1)

enum
{
	/* (the labels: one a source) */
	WIIU_RANDOM_SOURCE_SEED = 1,
	WIIU_RANDOM_SOURCE_DEVICE,
	WIIU_RANDOM_SOURCE_CLOCK,
	WIIU_RANDOM_SOURCE_JITTER,
	WIIU_RANDOM_SOURCE_INPUT,
	WIIU_RANDOM_SOURCE_REQUEST
};

struct wiiu_random_pool
{
	unsigned char state[64];
	/* the last controller sample of each channel (its hash), and how many
	have differed from the one before */
	unsigned char last_input[8][16];
	unsigned long input_samples;
	/* a seed saved by a good pool was mixed in */
	int seeded;
	unsigned long long counter;
};

void wiiu_random_pool_start(struct wiiu_random_pool *pool);
/* size bytes of a source into the pool, under its label */
void wiiu_random_pool_mix(struct wiiu_random_pool *pool, int source, const void *data, unsigned long size);
/* the seed's file as it was read (size bytes: none, an older start's 64,
or WIIU_RANDOM_SEED_FILE_SIZE): mixed in, and the pool is good if a good
pool saved it */
void wiiu_random_pool_seed(struct wiiu_random_pool *pool, const unsigned char *file, unsigned long size);
/* a controller's sample (channel 0 to 7) and when it came: mixed in, and
counted if it differs from that channel's last */
void wiiu_random_pool_input(struct wiiu_random_pool *pool, int channel, const void *sample, unsigned long size,
	unsigned long long tick);
/* 1 once long-lived keys may be made from the pool */
int wiiu_random_pool_good(const struct wiiu_random_pool *pool);
/* the next start's seed file (WIIU_RANDOM_SEED_FILE_SIZE bytes): made from
the pool, never the pool's own state */
void wiiu_random_pool_save(struct wiiu_random_pool *pool, unsigned char *file);
/* size random bytes; tick is the time of the request */
void wiiu_random_pool_bytes(struct wiiu_random_pool *pool, void *buffer, unsigned long size, unsigned long long tick);

#endif
