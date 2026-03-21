#undef _NDEBUG_
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#define ANNTP_IMPLEMENTATION
#include <anntp.h>

static unsigned int nfailed = 0;
static unsigned int ntests = 0;

void
assert(bool cond, char* desc)
{
	ntests++;

	if (!(cond)) {
		fprintf(stderr, "> testing `%s'... FAIL!\n", desc);
		nfailed++;
	} else {
		fprintf(stderr, "> testing `%s'... ok\n", desc);
	}
}

/*********************************************************************************************************************/

void
tests(void)
{
	
	AnntpConnection* tc = anntp_mkconn("news.eternal-september.org", "119", true);
	assert(tc != NULL, "make connection");
}

/*********************************************************************************************************************/

int
main(int argc, char** argv)
{
	anntp_init();
	(void)argc; (void)argv;
	tests();

	printf("> INFO: %d out of %d tests failed (%d succeeded).\n", nfailed, ntests, nfailed - ntests);
	return nfailed > 0 ? EXIT_FAILURE : EXIT_SUCCESS;
}

