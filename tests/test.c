#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ANNTP_IMPLEMENTATION
#include "anntp.h"

static unsigned int nfailed = 0;
static unsigned int ntests = 0;

static const char*
nntp_host(void)
{
	const char* host = getenv("NNTP_HOST");
	return host ? host : "news.eternal-september.org";
}

static const char*
nntp_port_plain(void)
{
	const char* port = getenv("NNTP_PORT_PLAIN");
	return port ? port : "119";
}

static const char*
nntp_port_tls(void)
{
	const char* port = getenv("NNTP_PORT_TLS");
	return port ? port : "563";
}

static const char*
nntp_group(void)
{
	const char* group = getenv("NNTP_GROUP");
	return group ? group : "eternal-september.talk";
}

static AnntpConnection*
mktestconn(bool tls)
{
	return anntp_mkconn(
		nntp_host(),
		tls ? nntp_port_tls() : nntp_port_plain(),
		tls
	);
}

void
require(bool cond, const char* desc)
{
	ntests++;
	if (!cond) {
		fprintf(stderr, "> testing `%s'... FAIL!\n", desc);
		nfailed++;
	} else {
		fprintf(stderr, "> testing `%s'... ok\n", desc);
	}
}

/*********************************************************************************************************************/

void
test_connection_tcp(void)
{
	AnntpConnection* c = mktestconn(false);
	require(c != NULL, "plaintext, unencrypted connections");

	anntp_freeconn(c);
}

void
test_connection_tls(void)
{
#ifdef ANNTP_TLS
	AnntpConnection* c = mktestconn(true);
	require(c != NULL, "encrypted connections");

	anntp_freeconn(c);
#else
	require(true, "skipped [TLS disabled]");
#endif
}

void
test_starttls(void)
{
#ifdef ANNTP_TLS
	AnntpConnection* c = mktestconn(false);
	require(c != NULL, "connection for STARTTLS");
	char line[1024];
	anntp_readline(c, line, 1024);
	require(anntp_starttls(c) == ANE_OK, "STARTTLS");
	require(c->ssl && c->ssl_ctx, "has STARTTLS made the OpenSSL context");
#else
	require(true, "skipped [TLS disabled]");
#endif
}

void
test_read(void)
{
	AnntpConnection* c = mktestconn(false);

	char l[256] = { 0 };
	require(anntp_readline(c, l, 256) > 0, "reading");

	anntp_freeconn(c);
}

void
test_read_tls(void)
{
#ifdef ANNTP_TLS
	AnntpConnection* c = mktestconn(true);
	require(c != NULL, "connection for read tls test");

	char l[256] = { 0 };
	require(anntp_readline(c, l, 255) > 0, "reading line over TLS");

	anntp_freeconn(c);
#else
	require(true, "skipped [TLS disabled]");
#endif
}

void
test_auth(void)
{
	AnntpConnection* c = mktestconn(false);
	require(c != NULL, "connection for AUTH test");

	const char* login = getenv("NNTP_LOGIN");
	const char* pass = getenv("NNTP_PASS");
	if (!login || !pass) {
		require(true, "skipped auth test, NNTP_LOGIN or NNTP_PASS are unset");
		return;
	}

	char line[256];
	anntp_readline(c, line, sizeof(line));

	int err = anntp_auth(c, login, pass);

	require(err == ANE_OK, "authentication");

	anntp_freeconn(c);
}

static int
count_cb(const char* line, void* extra)
{
	size_t* count = (size_t*)extra;
	(*count)++;
	(void)line;
	return 0;
}

void
test_list(void)
{
	AnntpConnection* c = mktestconn(false);
	require(c != NULL, "connection for LIST test");

	char line[512];
	ssize_t n = anntp_readline(c, line, sizeof(line));
	require(n > 0, "read greeting before LIST");

	n = anntp_writeline(c, "LIST");
	require(n > 0, "send LIST");

	n = anntp_readline(c, line, sizeof(line));
	require(n > 0, "read LIST response");
	require(strncmp(line, "215", 3) == 0, "LIST response code");

	size_t count = 0;
	int err = anntp_readdot_cb(c, count_cb, &count);
	require(err == ANE_OK, "anntp_readdot_cb");
	require(count > 0, "received at least one LIST entry");

	anntp_freeconn(c);
}

void
test_group(void)
{
	AnntpConnection* c = mktestconn(false);
	require(c != NULL, "connection for GROUP test");

	char line[256];
	anntp_readline(c, line, sizeof(line));

	AnntpGroup g;
	int err = anntp_group(c, nntp_group(), &g);
	require(err == ANE_OK, "groups");

	anntp_freeconn(c);
}

void
test_article(void)
{
	AnntpConnection* c = mktestconn(false);
	require(c != NULL, "connection for ARTICLE test");

	char line[256];
	anntp_readline(c, line, sizeof(line));

	AnntpGroup g;
	int err = anntp_group(c, nntp_group(), &g);
	require(err == ANE_OK, "group for article");

	AnntpArticle art;
	memset(&art, 0, sizeof(art));

	ssize_t r = anntp_article(c, g.first, &art);

	require(r > 0, "anntp_article fetch");
	require(art.body != NULL, "article body present");

	require(art.from != NULL || art.id != NULL, "some headers parsed");

	anntp_article_free(&art);
	anntp_freeconn(c);
}

static int
article_count_cb(const char* line, void* extra)
{
	size_t* count = (size_t*)extra;
	if (line && line[0] != '\0')
		(*count)++;
	return 0;
}

void
test_article_cb(void)
{
	AnntpConnection* c = mktestconn(false);
	require(c != NULL, "connection for ARTICLE_CB test");

	char line[256];
	anntp_readline(c, line, sizeof(line));

	AnntpGroup g;
	int err = anntp_group(c, nntp_group(), &g);
	require(err == ANE_OK, "group for article_cb");

	size_t count = 0;

	err = anntp_article_cb(c, g.first, article_count_cb, &count);

	require(err == ANE_OK, "anntp_article_cb execution");
	require(count > 0, "article_cb received lines");

	anntp_freeconn(c);
}

void
test_overview(void)
{
	AnntpConnection* c = mktestconn(false);
	require(c != NULL, "connection for OVERVIEW test");

	char line[256];
	anntp_readline(c, line, sizeof(line));

	AnntpGroup g;
	int err = anntp_group(c, nntp_group(), &g);
	require(err == ANE_OK, "group for overview");

	AnntpOverview ov;
	memset(&ov, 0, sizeof(ov));

	/* small range to avoid huge downloads */
	ssize_t n = anntp_overview(c, g.first, g.first + 10, &ov);

	require(n > 0, "anntp_overview fetch");
	require(ov.count > 0, "overview has entries");
	require(ov.lines != NULL, "overview lines allocated");

	/* make sure the server also works */
	require(ov.lines[0] != NULL, "first overview line exists");

	anntp_overview_free(&ov);
	anntp_freeconn(c);
}

static int
overview_count_cb(const char* line, void* extra)
{
	size_t* n = (size_t*)extra;
	if (line && line[0] != '\0')
		(*n)++;
	return 0;
}

void
test_overview_cb(void)
{
	AnntpConnection* c = mktestconn(false);
	require(c != NULL, "connection for OVERVIEW_CB test");

	char line[256];
	anntp_readline(c, line, sizeof(line));

	AnntpGroup g;
	int err = anntp_group(c, nntp_group(), &g);
	require(err == ANE_OK, "group for overview_cb");

	size_t count = 0;

	err = anntp_overview_cb(c, g.first, g.first + 10, overview_count_cb, &count);

	require(err == ANE_OK, "anntp_overview_cb execution");
	require(count > 0, "overview_cb received lines");

	anntp_freeconn(c);
}

/*********************************************************************************************************************/

int
main(void)
{
	anntp_init();

	test_connection_tcp();
	test_connection_tls();
	test_starttls();
	test_read();
	test_read_tls();
	test_auth();
	test_group();
	test_list();
	test_article();
	test_article_cb();
	test_overview();
	test_overview_cb();

	printf("> INFO: %u out of %u tests failed (%u succeeded).\n",
			nfailed, ntests, ntests - nfailed);

	return nfailed > 0 ? EXIT_FAILURE : EXIT_SUCCESS;
}

