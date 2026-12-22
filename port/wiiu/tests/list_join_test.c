/*
The game list leaves out the games this build can't join (game_list_text.c's
game_list_order, asked by wiiu_browser_screen.c with the game's
game_list_rules.h): a Delta host's game is listed whatever network version
it announces, another only by a version in the range, a closed one never;
and the lists' filter still applies.
*/

#include <stdio.h>
#include <string.h>

#include "wiiu_game_list.h"
#include "game_list_rules.h"

#define INVITE(digit) \
	digit digit digit digit digit digit digit digit digit digit digit digit digit digit digit digit \
	digit digit digit digit digit digit digit digit digit digit digit digit digit digit digit digit \
	digit digit digit digit digit digit digit digit digit digit digit digit digit digit digit digit \
	digit digit digit digit digit digit digit digit digit digit digit digit digit digit digit digit

/* (invite name map engine gametype players maximum version region state,
then the host's platform, hosting and protocol) */
static const char list_text[] =
	"warthog-list 1 6\n"
	INVITE("1") "\tIn range\tbloodgulch\t2\tslayer\t6\t16\t44\t\topen\tpc\tdedicated\tlegacy\n"
	INVITE("2") "\tToo new\tbloodgulch\t2\tslayer\t5\t16\t47\t\topen\tpc\tdedicated\tlegacy\n"
	INVITE("3") "\tDelta too new\tbloodgulch\t2\tslayer\t4\t16\t47\t\topen\tpc\tdedicated\tdelta\n"
	INVITE("4") "\tNo number\tbloodgulch\t2\tslayer\t3\t16\t0\t\topen\n"
	INVITE("5") "\tClosed\tbloodgulch\t2\tslayer\t2\t16\t32812\t\topen\tpc\tdedicated\tdelta\n"
	INVITE("6") "\tCo-op\tlevels\\a10\\a10\t0\tCo-op\t1\t4\t44\t\topen\tpc\tclient\tdelta\n"
	"end\n";

static int delta_spoken = 1;

static int joinable_test(const struct game_list_game *game)
{
	return game_list_joinable(game->version, game->delta && delta_spoken, 31, 44);
}

static int listed(const struct game_list *list, const unsigned char *order, int count, const char *name)
{
	int index;

	for (index = 0; index < count; index++)
	{
		if (!strcmp(list->games[order[index]].name, name))
			return 1;
	}
	return 0;
}

int main(void)
{
	static struct game_list list;
	unsigned char order[GAME_LIST_MAXIMUM_GAMES];
	int failures = 0, count;

	if (game_list_parse(list_text, sizeof(list_text) - 1, &list) != GAME_LIST_OK || list.count != 6)
	{
		fprintf(stderr, "list_join_test: the list did not parse (%d games)\n", list.count);
		return 1;
	}
	/* the protocol field */
	failures += list.games[0].delta != 0;
	failures += list.games[2].delta != 1;
	failures += list.games[3].delta != 0;
	/* every game without the rule (debug.show_all_games) */
	failures += game_list_order(&list, order, 0, NULL) != 6;
	/* this build's: in range, the Delta host's and the co-op game, most
	players first */
	count = game_list_order(&list, order, 0, joinable_test);
	failures += count != 3;
	failures += !listed(&list, order, count, "In range");
	failures += !listed(&list, order, count, "Delta too new");
	failures += !listed(&list, order, count, "Co-op");
	failures += count == 3 && strcmp(list.games[order[0]].name, "In range") != 0;
	/* a build that plays as an OpenCE client only: by the number alone */
	delta_spoken = 0;
	count = game_list_order(&list, order, 0, joinable_test);
	failures += count != 2 || listed(&list, order, count, "Delta too new");
	delta_spoken = 1;
	/* with the lists' filter: multiplayer, then co-op */
	count = game_list_order(&list, order, 1, joinable_test);
	failures += count != 2 || listed(&list, order, count, "Co-op");
	count = game_list_order(&list, order, 2, joinable_test);
	failures += count != 1 || !listed(&list, order, count, "Co-op");
	if (failures)
	{
		fprintf(stderr, "list_join_test: %d failed\n", failures);
		return 1;
	}
	printf("list_join_test: ok\n");
	return 0;
}
