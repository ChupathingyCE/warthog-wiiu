/*
WIIU_CONSOLE_LINK.C

Link Profile on the Wii U (the game's port/console/link/console_link.h):
the hooks it asks of the console. Its requests go to the site over HTTPS
(the game's port/console/https over src/wiiu_https.c, the site's key
pinned), on a thread of its own that the game's end waits for
(thread_stop.h), with a stack that has room for the TLS session. The
device key and the linked profile are kept on the SD card beside the game:
wiiu/apps/halo/delta_device.key and delta_link.txt. Delta Peer's PROFILE
carries console_profile_id() (HALO_CONSOLE_PROFILE_ID).
*/

#include <pthread.h>
#include <string.h>

#include <coreinit/mutex.h>
#include <coreinit/time.h>

#include "posix.h"
#include "thread_stop.h"
#include "console_link.h"
#include "port/console/https/console_https.h"
#include "wiiu_port.h"

int wiiu_online_request(const char *path, const char *body, int *status, char *reply, int reply_size);

/* (the requests' frames and Monocypher's, and the TLS session's arena and
Mbed TLS's frames: console_https.h) */
#define LINK_STACK (64 * 1024 + CONSOLE_HTTPS_STACK_SIZE)

static OSMutex link_lock;
static int link_started;

struct link_thread
{
	void (*function)(void *context);
	void *context;
	/* (thread_stop_enter's, for thread_stop_leave) */
	int slot;
};

static struct link_thread link_thread_start;

static void *link_thread(void *parameter)
{
	struct link_thread *start = parameter;

	start->function(start->context);
	thread_stop_leave(start->slot);
	return NULL;
}

static int link_start_thread(void (*function)(void *context), void *context)
{
	/* (console_link.c runs one at a time, so one start's place is enough) */
	pthread_attr_t attributes;
	pthread_t thread;
	int slot = thread_stop_enter("Delta link", 1), result;

	/* (as thread_stop_create makes one, counted so the game's end waits for
	it, with a stack of LINK_STACK; a full table still starts it, uncounted) */
	if (slot < 0 && thread_stop_requested())
		return 0;
	link_thread_start.function = function;
	link_thread_start.context = context;
	link_thread_start.slot = slot;
	pthread_attr_init(&attributes);
	pthread_attr_setstacksize(&attributes, LINK_STACK);
	result = pthread_create(&thread, &attributes, link_thread, &link_thread_start);
	pthread_attr_destroy(&attributes);
	if (result != 0)
	{
		thread_stop_leave(slot);
		return 0;
	}
	pthread_detach(thread);
	return 1;
}

static void link_enter(void)
{
	OSLockMutex(&link_lock);
}

static void link_leave(void)
{
	OSUnlockMutex(&link_lock);
}

static void link_random(void *buffer, int size)
{
	/* (wiiu_net.c's pool: the clock's jitter and the SD card's seed) */
	posix_random_bytes(buffer, (posix_ulong)size);
}

static unsigned long link_milliseconds(void)
{
	return (unsigned long)OSTicksToMilliseconds(OSGetSystemTime());
}

static void link_log(const char *text)
{
	wiiu_log("%s", text);
}

/* a request over HTTPS (console_link.h's https_request): 1 if an answer
came. One that fails the site's key or name check gets no answer, and
nothing is sent another way */
static int link_https_request(const char *path, const char *body, int *status, char *reply, int reply_size)
{
	if (reply_size <= 0 || !wiiu_network_start())
		return 0;
	wiiu_https_start();
	return console_https_site_request(path, body, status, reply, reply_size);
}

static const struct console_link_port wiiu_link_port =
{
	"wiiu",
	"Warthog Wii U",
	"fs:/vol/external01/wiiu/apps/halo/delta_device.key",
	"fs:/vol/external01/wiiu/apps/halo/delta_link.txt",
	wiiu_online_request,
	/* (used in place of the plain request) */
	link_https_request,
	link_start_thread,
	link_enter,
	link_leave,
	link_random,
	link_milliseconds,
	link_log,
};

/* the main thread's, before the panel or Delta Peer asks */
void wiiu_console_link_start(void)
{
	if (link_started)
		return;
	link_started = 1;
	OSInitMutex(&link_lock);
	console_link_initialize(&wiiu_link_port);
}

int console_profile_id(unsigned char *id)
{
	wiiu_console_link_start();
	return console_link_player_id(id);
}
