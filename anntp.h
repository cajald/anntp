/**
 ** anntp v0.1.0 - public-domain nntp client implementation in C - by Mario Rosell an contributors
 **                THE SOFTWARE IS PROVIDED ``AS IS'', WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED.
 **                    use at your own risk.
 ** Add:
 ** 	#define ANNTP_IMPLEMENTATION
 **
 ** before including anntp on exactly ONE C or C++ file to generate all implementation code. Else you will get
 ** ``undefined reference to ...'' erorrs :).
 **
 ** It should look something like:
 **
 ** 	#include ...
 ** 	#include ...
 ** 	#define ANNTP_IMPLEMENTATION
 ** 	[extra config here]
 **     #include "anntp.h"
 **
 ** You can define ANNTP_BUFSIZE to set the buffer size for networking, ANNTP_MALLOC and ANNTP_FREE for the memory
 ** allocator and free function, respectively, and ANNTP_API to add a declaration specifier for all API functions.
 **
 ** You can also define ANNTP_STRDUP to set a custom (perhaps portable) string duplication function.
 **
 ** NOTES
 ** - This library is slow (although work is being done to make it better).
 ** - This library has and will always have a limited API by design.
 ** - This library is in development, everything can change fast.
 ** - This library doesn't work in Windows, and I doubt it will be easy to port...
 ** + This library is small, relatively readable to be networked C, and hackable.
 ** + This library is minimalist.
 ** + This library is very easy to use.
 ** + This library has good error handling.
 ** + This library uses idiomatic C.
 ** + This library exists, which makes it one of the first mantained
 ** 	exclusively-NNTP libraries.
 **
 ** The model is based on connections, which are basically client-server, command-response abstractions. The rest is
 ** pretty straight forward.
 **
 ** LICENSE
 **   See the ./LICENSE file on the distribution (or click the LICENSE link on the Git viewer) to see copyright info.
 **
 **   Exclusively CC0.
 **
 ** CONTRIBUTORS
 ** - Mario Rosell <mario@mariorosell.es>	Most things
 **
 **/

#ifndef ANNTP_H
#define ANNTP_H

#include <arpa/inet.h>   /* for inet_ntoa, inet_ntop */
#include <errno.h>       /* for errno */
#include <netdb.h>       /* for gethostbyname, struct hostent */
#include <netinet/in.h>  /* for struct in_addr */
#include <stddef.h>      /* for size_t */
#include <stdio.h>       /* for fprintf, perror, stderr */
#include <stdlib.h>      /* for malloc, free */
#include <string.h>      /* for memset, memcpy, strdup */
#include <sys/socket.h>  /* for socket, connect */
#include <unistd.h>      /* for close */
#include <fcntl.h>       /* for fcntl */

#ifdef ANNTP_TLS
#include <openssl/ssl.h>
#include <openssl/err.h>
#endif

/*** config ***/

#ifdef _WIN32
#       error This project uses the Anntp library, which is not compatible with Windows, sorry :(
#endif

#ifndef ANNTP_MALLOC
#       define ANNTP_MALLOC malloc
#endif

#ifndef ANNTP_FREE
#       define ANNTP_FREE free
#endif

#ifndef ANNTP_REALLOC
#	define ANNTP_REALLOC realloc
#endif

#ifndef ANNTP_BUFSIZE
#       define ANNTP_BUFSIZE 0x1000
#endif

#ifndef ANNTP_ARTBODY_MAXLEN
#	define ANNTP_ARTBODY_MAXLEN 0x10000
#endif

#ifndef ANNTP_API
#       define ANNTP_API extern
#endif

#ifndef ANNTP_PRINTF
#	define ANNTP_PRINTF printf
#endif

#ifndef ANNTP_STRDUP
#	if (defined(__GNUC__) && defined(_GNU_SOURCE)) || (defined(_POSIX_C_SOURCE) && _POSIX_C_SOURCE >= 200809L)
#		define ANNTP_STRDUP strdup
#	else
#		define ANNTP_STRDUP anntp__NC__strdup
static char*
anntp__NC__strdup(const char* s) {
	size_t len = strlen(s) + 1;
	char* p = (char*)malloc(len);
	if (p) memcpy(p, s, len);
	return p;
}
#	endif
#endif

/*** defs ***/

#define Bool char
#define true 1
#define false 0 
#define AERR(x) ((AnntpErrCode)(x < 0 ? x + x : x))
#define ANNTP_ISERR(x) ((x) < 0)
#define ANNTP_ENCODEERR(x) (-(ssize_t)(x))

typedef unsigned char uchar_t;
typedef long AnntpArticleNumber;

enum anntp_state {
	ANS_OFF,
	ANS_CONNECTING,
	ANS_READY,
	ANS_ERROR,
};

/* NOTE: often given as negative for functions returning ssize_t */
enum anntp_errcode {
	ANE_OK = 0,
	ANE_PARAMS,
	ANE_TLS,
	ANE_IO,
	ANE_PROTO,
	ANE_AUTH,
};

typedef enum anntp_state AnntpState;
typedef enum anntp_errcode AnntpErrCode;

struct anntp_connection {
	int             fd;           /* socket file descriptor */
	AnntpState      state;        /* current connection state */
	Bool            use_tls;      /* whether to use TLS */
	char*           host;         /* hostname string */
	struct hostent* host_he;      /* resolved host entry */
	struct in_addr  addr;         /* resolved IP address */
	uchar_t         read_buffer[ANNTP_BUFSIZE]; /* read buffer */
	size_t          read_pos;     /* used for buffering */
	size_t          read_len;     /* length of data in buffer */
	struct timeval  timeout;      /* the timeout for every socket op */
	int             timeout_ms;   /* the timeout for every socket op in milliseconds */
#ifdef ANNTP_TLS
	SSL*            ssl;          /* TLS session */
	SSL_CTX*        ssl_ctx;      /* TLS session with extra shit i don't care about */
#endif
};

struct anntp_group {
	char* name;
	AnntpArticleNumber first;
	AnntpArticleNumber last;
	char mode; /* y for posting allowed, n for no posting allowed, m for moderated */
};

struct anntp_article {
	AnntpArticleNumber n;
	char*              id;
	char*              from;
	char*              date;
	char*              body;
};

struct anntp_overview {
	char** lines;
	size_t count;
};

typedef struct anntp_connection AnntpConnection;
typedef struct anntp_article AnntpArticle;
typedef struct anntp_overview AnntpOverview;
typedef struct anntp_group AnntpGroup;

typedef int (*AnntpLineCb)(const char* line, void* extra);

/*** function declarations ***/

ANNTP_API void             anntp_init(void);
ANNTP_API AnntpConnection* anntp_mkconn(const char* host, const char* port, Bool tls);
ANNTP_API void             anntp_freeconn(AnntpConnection* conn);
ANNTP_API void             anntp_settimeout(AnntpConnection* conn, int milis);
ANNTP_API ssize_t          anntp_read(AnntpConnection* conn, uchar_t* buf, size_t bufsize);
ANNTP_API ssize_t          anntp_write(AnntpConnection* conn, const uchar_t* buf, size_t bufsize);
ANNTP_API int              anntp_group(AnntpConnection* conn, const char* group, AnntpGroup* out_group);
ANNTP_API ssize_t          anntp_article(AnntpConnection*, size_t num, AnntpArticle* out_art);
ANNTP_API void             anntp_article_free(AnntpArticle* art);
ANNTP_API int              anntp_article_cb(AnntpConnection* cv, size_t n, AnntpLineCb cb, void* extra);
ANNTP_API void             anntp_overview_free(AnntpOverview* ov);
ANNTP_API ssize_t          anntp_overview(AnntpConnection* cv, size_t start, size_t end, AnntpOverview* ov);
ANNTP_API int              anntp_overview_cb(AnntpConnection*, size_t start, size_t end, AnntpLineCb, void*);
ANNTP_API ssize_t          anntp_write_all(AnntpConnection* conn, const uchar_t* buf, size_t bufsize);
ANNTP_API ssize_t          anntp_writeline(AnntpConnection* conn, const char* buf);
ANNTP_API ssize_t          anntp_readline(AnntpConnection* conn, char* buf, size_t maxlen);
ANNTP_API ssize_t          anntp_readdot(AnntpConnection* conn, char* buf, size_t maxlen);
ANNTP_API int              anntp_readdot_cb(AnntpConnection* conn, AnntpLineCb cb, void* extra);
ANNTP_API int              anntp_auth(AnntpConnection* conn, const char* login, const char* password);
ANNTP_API char*            anntp_strerror(AnntpErrCode err);
ANNTP_API AnntpErrCode     anntp_starttls(AnntpConnection* conn);
 
#endif /* ANNTP_H */

#ifdef ANNTP_IMPLEMENTATION

#ifndef ANNTP_IMPLEMENTATION_ONCE
#define ANNTP_IMPLEMENTATION_ONCE

static ssize_t _afillbuf(AnntpConnection* c);
static AnntpErrCode _anntp_tls_upgrade(AnntpConnection* c);

void
anntp_init(void)
{
#ifdef ANNTP_TLS
	SSL_load_error_strings();
	SSL_library_init();
	OpenSSL_add_ssl_algorithms();
#endif
}

/* create connection */
AnntpConnection*
anntp_mkconn(const char* host, const char* port, Bool tls)
{
	AnntpConnection* cv = (AnntpConnection*)ANNTP_MALLOC(sizeof(AnntpConnection));
	if (!cv) return NULL;

	memset(cv, 0, sizeof(*cv));
	cv->host = ANNTP_STRDUP(host);
	cv->use_tls = tls;
	cv->state = ANS_OFF;
	cv->fd = -1;

	/* create socket */
	cv->fd = socket(AF_INET, SOCK_STREAM, 0);
	if (cv->fd < 0) {
		ANNTP_PRINTF("anntp - making socket: %s\n", strerror(errno));
		goto cleanup;
	}

	/* make socket blocking for greeting */
	int flags = fcntl(cv->fd, F_GETFL, 0);
	flags &= ~O_NONBLOCK;
	fcntl(cv->fd, F_SETFL, flags);

	/* resolve host */
	struct addrinfo hints, *res = NULL;
	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;

	int err = getaddrinfo(host, port, &hints, &res);
	if (err != 0 || !res) {
		ANNTP_PRINTF("anntp - cant resolve host `%s': %s\n", host, gai_strerror(err));
		goto cleanup;
	}

	struct sockaddr_in* sa = (struct sockaddr_in*)res->ai_addr;
	cv->addr = sa->sin_addr;

	if (connect(cv->fd, (struct sockaddr*)sa, sizeof(*sa)) < 0) {
		ANNTP_PRINTF("anntp - connecting: %s\n", strerror(errno));
		goto cleanup_addr;
	}

	cv->state = ANS_CONNECTING;

#ifdef ANNTP_TLS
	if (tls) {
		if (_anntp_tls_upgrade(cv) != ANE_OK)
			goto cleanup_addr;
	}

#endif

	cv->state = ANS_READY;

	freeaddrinfo(res);
	return cv;

cleanup_addr:
	freeaddrinfo(res);
cleanup:
	if (cv->host) ANNTP_FREE(cv->host);
	if (cv->fd >= 0) close(cv->fd);
	ANNTP_FREE(cv);
	return NULL;
}

void
anntp_settimeout(AnntpConnection* cv, int millis)
{
	if (!cv || cv->fd < 0 || millis < 0)
		return;
	if (millis < 0) millis = 0;

	cv->timeout.tv_sec = millis / 1000;
	cv->timeout.tv_usec = (millis % 1000) * 1000;
	cv->timeout_ms = millis;

	setsockopt(cv->fd, SOL_SOCKET, SO_RCVTIMEO,
		&cv->timeout, sizeof(cv->timeout));
	setsockopt(cv->fd, SOL_SOCKET, SO_SNDTIMEO,
		&cv->timeout, sizeof(cv->timeout));
}

ssize_t
anntp_overview(AnntpConnection* cv, size_t start, size_t end, AnntpOverview* ov)
{
	if (!cv || !ov || start > end)
		return ANNTP_ENCODEERR(ANE_PARAMS);

	char cmd[ANNTP_BUFSIZE];
	char line[ANNTP_BUFSIZE];

	memset(ov, 0, sizeof(*ov));

	snprintf(cmd, sizeof(cmd), "XOVER %zu-%zu", start, end);

	if (anntp_writeline(cv, cmd) <= 0)
		return ANNTP_ENCODEERR(ANE_IO);

	ssize_t r = anntp_readline(cv, line, sizeof(line));
	if (r <= 0)
		return ANNTP_ENCODEERR(ANE_IO);

	/* expect 224 */
	if (strncmp(line, "224", 3) != 0)
		return ANNTP_ENCODEERR(ANE_PROTO);

	size_t cap = 16;
	ov->lines = (char**)ANNTP_MALLOC(sizeof(char*) * cap);
	if (!ov->lines)
		return ANNTP_ENCODEERR(ANE_IO);

	size_t count = 0;

	for (;;) {
		r = anntp_readline(cv, line, sizeof(line));
		if (r <= 0)
			goto error;

		/* end */
		if (strcmp(line, ".\r\n") == 0)
			break;

		/* grow */
		if (count >= cap) {
			size_t ncap = cap * 2;
			char** tmp = (char**)ANNTP_REALLOC(ov->lines, sizeof(char*) * ncap);
			if (!tmp)
				goto error;

			ov->lines = tmp;
			cap = ncap;
		}

		/* handle dot-stuffing */
		char* out = line;
		if (out[0] == '.' && out[1] == '.')
			out++;

		/* strip trailing newline */
		size_t len = strlen(out);
		while (len && (out[len-1] == '\n' || out[len-1] == '\r'))
			out[--len] = '\0';

		ov->lines[count] = ANNTP_STRDUP(out);
		if (!ov->lines[count])
			goto error;

		count++;
	}

	ov->count = count;
	return (ssize_t)count;

error:
	if (ov->lines) {
		for (size_t i = 0; i < count; i++)
			ANNTP_FREE(ov->lines[i]);
		ANNTP_FREE(ov->lines);
	}

	memset(ov, 0, sizeof(*ov));
	return ANNTP_ENCODEERR(ANE_IO);
}

int
anntp_overview_cb(AnntpConnection* cv, size_t start, size_t end, AnntpLineCb cb, void* extra)
{
	if (!cv || !cb || start > end)
		return ANE_PARAMS;

	char cmd[ANNTP_BUFSIZE];
	char line[ANNTP_BUFSIZE];

	snprintf(cmd, sizeof(cmd), "XOVER %zu-%zu", start, end);

	if (anntp_writeline(cv, cmd) <= 0)
		return ANE_IO;

	ssize_t r = anntp_readline(cv, line, sizeof(line));
	if (r <= 0)
		return ANE_IO;

	/* expect 224 */
	if (strncmp(line, "224", 3) != 0)
		return ANE_PROTO;

	for (;;) {
		r = anntp_readline(cv, line, sizeof(line));
		if (r <= 0)
			return ANE_IO;

		/* end of response */
		if (strcmp(line, ".\r\n") == 0)
			break;

		/* dot-stuffing removal */
		char* out = line;
		if (out[0] == '.' && out[1] == '.')
			out++;

		/* strip CRLF for callback */
		size_t len = strlen(out);
		while (len && (out[len-1] == '\n' || out[len-1] == '\r'))
			out[--len] = '\0';

		if (cb(out, extra) != 0)
			return ANE_OK; /* user aborted early */
	}

	return ANE_OK;
} 

static char*
anntp__trim_left(char* s)
{
	while (*s == ' ' || *s == '\t')
		s++;
	return s;
}

ssize_t
anntp_article(AnntpConnection* cv, size_t n, AnntpArticle* art)
{
	if (!cv || !art)
		return ANNTP_ENCODEERR(ANE_PARAMS);

	char cmd[ANNTP_BUFSIZE];
	char line[ANNTP_BUFSIZE];

	memset(art, 0, sizeof(*art));

	snprintf(cmd, sizeof(cmd), "ARTICLE %zu", n);

	if (anntp_writeline(cv, cmd) <= 0)
		return ANNTP_ENCODEERR(ANE_IO);

	ssize_t r = anntp_readline(cv, line, sizeof(line));
	if (r <= 0)
		return ANNTP_ENCODEERR(ANE_IO);

	if (strncmp(line, "220", 3) != 0)
		return ANNTP_ENCODEERR(ANE_PROTO);

	char* buf = (char*)ANNTP_MALLOC(ANNTP_ARTBODY_MAXLEN);
	if (!buf)
		return ANNTP_ENCODEERR(ANE_IO);

	ssize_t len = anntp_readdot(cv, buf, ANNTP_ARTBODY_MAXLEN);
	if (len < 0)
		goto error;

	char* p = buf;
	char* body_start = NULL;

	while (*p) {
		char* line_start = p;

		char* nl = strchr(p, '\n');
		if (!nl)
			break;

		*nl = '\0';
		p = nl + 1;

		/* end of headers */
		if (line_start[0] == '\r' || line_start[0] == '\0') {
			body_start = p;
			break;
		}

		if (strncmp(line_start, "Message-ID:", 11) == 0) {
			char* v = anntp__trim_left(line_start + 11);
			art->id = ANNTP_STRDUP(v);
		}
		else if (strncmp(line_start, "From:", 5) == 0) {
			char* v = anntp__trim_left(line_start + 5);
			art->from = ANNTP_STRDUP(v);
		}
		else if (strncmp(line_start, "Date:", 5) == 0) {
			char* v = anntp__trim_left(line_start + 5);
			art->date = ANNTP_STRDUP(v);
		}
	}

	if (body_start) {
		size_t blen = strlen(body_start);
		art->body = (char*)ANNTP_MALLOC(blen + 1);
		if (!art->body)
			goto error;

		memcpy(art->body, body_start, blen + 1);
	}

	ANNTP_FREE(buf);
	return (ssize_t)len;

error:
	anntp_article_free(art);
	ANNTP_FREE(buf);
	return ANNTP_ENCODEERR(ANE_IO);
}

void
anntp_article_free(AnntpArticle* art)
{
	if (!art)
		return;

	if (art->id) {
		ANNTP_FREE(art->id);
		art->id = NULL;
	}

	if (art->from) {
		ANNTP_FREE(art->from);
		art->from = NULL;
	}

	if (art->date) {
		ANNTP_FREE(art->date);
		art->date = NULL;
	}

	if (art->body) {
		ANNTP_FREE(art->body);
		art->body = NULL;
	}

	art->n = 0;
}

int
anntp_article_cb(AnntpConnection* cv, size_t n, AnntpLineCb cb, void* extra)
{
	if (!cv || !cb)
		return ANE_PARAMS;

	char cmd[ANNTP_BUFSIZE];
	char line[ANNTP_BUFSIZE];

	snprintf(cmd, sizeof(cmd), "ARTICLE %zu", n);

	if (anntp_writeline(cv, cmd) <= 0)
		return ANE_IO;

	ssize_t r = anntp_readline(cv, line, sizeof(line));
	if (r <= 0)
		return ANE_IO;

	if (strncmp(line, "220", 3) != 0)
		return ANE_PROTO;

	/* stream dot-terminated response */
	int in_headers = 1;

	for (;;) {
		r = anntp_readline(cv, line, sizeof(line));
		if (r <= 0)
			return ANE_IO;

		/* end of article */
		if (strcmp(line, ".\r\n") == 0)
			break;

		/* dot-stuffing removal */
		char* out = line;
		if (out[0] == '.' && out[1] == '.')
			out++;

		/* header/body split */
		if (in_headers) {
			if (out[0] == '\r' || out[0] == '\n') {
				in_headers = 0;
				continue;
			}
		}

		/* callback */
		if (cb(out, extra) != 0)
			return ANE_OK;
	}

	return ANE_OK;
}

void
anntp_freeconn(AnntpConnection* cv)
{
	if (!cv) return;

#ifdef ANNTP_TLS
	if (cv->ssl) {
		SSL_shutdown(cv->ssl);
		SSL_free(cv->ssl);
	}

	if (cv->ssl_ctx)
		SSL_CTX_free(cv->ssl_ctx);
#endif

	if (cv->fd >= 0) close(cv->fd);
	if (cv->host) ANNTP_FREE(cv->host);
	ANNTP_FREE(cv);
}

int
anntp_group(AnntpConnection* cv, const char* group, AnntpGroup* out)
{
	if (!cv || !group || !out)
		return ANE_PARAMS;

	char cmd[ANNTP_BUFSIZE];
	snprintf(cmd, sizeof(cmd), "GROUP %s", group);

	if (anntp_writeline(cv, cmd) <= 0)
		return ANE_IO;

	char line[ANNTP_BUFSIZE];
	if (anntp_readline(cv, line, sizeof(line)) <= 0)
		return ANE_IO;

	if (strncmp(line, "211", 3) != 0)
		return ANE_PROTO;

	int count;
	int first, last;
	char mode = '?';
	char name[128];

	/* validate */
	int parsed = sscanf(line, "211 %d %d %d %127s", &count, &first, &last, name);
	if (parsed < 4) {
		return ANE_PROTO;
	}

	out->name = ANNTP_STRDUP(name);
	if (!out->name)
		return ANNTP_ENCODEERR(ANE_IO);
	out->first = (AnntpArticleNumber)first;
	out->last = (AnntpArticleNumber)last;
	out->mode = mode;

	return ANE_OK;
}

ssize_t
anntp_read(AnntpConnection* cv, uchar_t* buf, size_t len)
{
	if (!cv || !buf) return ANNTP_ENCODEERR(ANE_PARAMS);

#ifdef ANNTP_TLS
	if (cv->use_tls && cv->ssl) {
		int n = SSL_read(cv->ssl, buf, (int)len);
		return (n <= 0) ? ANNTP_ENCODEERR(ANE_TLS) : n;
	}
#endif

	ssize_t n = read(cv->fd, buf, len);
	return (n < 0) ? ANNTP_ENCODEERR(ANE_IO) : n;
}

ssize_t
anntp_write(AnntpConnection* cv, const uchar_t* buf, size_t len)
{
	if (!cv || !buf) return ANNTP_ENCODEERR(ANE_PARAMS);

#ifdef ANNTP_TLS
	if (cv->use_tls && cv->ssl) {
		int n = SSL_write(cv->ssl, buf, (int)len);
		return (n <= 0) ? ANNTP_ENCODEERR(ANE_TLS) : n;
	}
#endif

	ssize_t n = write(cv->fd, buf, (int)len);
	return (n < 0) ? ANNTP_ENCODEERR(ANE_IO) : n;
}

ssize_t
anntp_write_all(AnntpConnection* cv, const uchar_t* buf, size_t len)
{
	size_t sent = 0;
	while (sent < len) {
		ssize_t n = anntp_write(cv, buf + sent, len - sent);
		if (n <= 0) return n;
		sent += (size_t)n;
	}
	return (ssize_t)sent;
}

ssize_t
anntp_readline(AnntpConnection* cv, char* buf, size_t maxlen)
{
	if (!cv || !buf || maxlen == 0) return ANNTP_ENCODEERR(ANE_PARAMS);

	size_t pos = 0;

	while (pos < maxlen - 1) {
		/* refill buffer if empty */
		if (cv->read_pos >= cv->read_len) {
			ssize_t n = _afillbuf(cv);
			if (n <= 0) {
				if (pos == 0) return n;
				break;
			}
		}

		char ch = (char)cv->read_buffer[cv->read_pos++];
		buf[pos++] = ch;

		if (ch == '\n')
			break;
	}

	buf[pos] = '\0';
	return (ssize_t)pos;
}

ssize_t
anntp_writeline(AnntpConnection* cv, const char* line)
{
	if (!cv || !line)
		return ANNTP_ENCODEERR(ANE_PARAMS);

	size_t len = strlen(line);
	ssize_t n;

	/* write the line itself */
	n = anntp_write_all(cv, (const uchar_t*)line, len);
	if (n <= 0) return n;

	/* write CRLF */
	n = anntp_write_all(cv, (const uchar_t*)"\r\n", 2);
	return n;
}

ssize_t
anntp_readdot(AnntpConnection* cv, char* buf, size_t maxlen)
{
	if (!cv || !buf) return -1;

	char* line = (char*)ANNTP_MALLOC(ANNTP_BUFSIZE);
	if (!line) return ANNTP_ENCODEERR(ANE_IO);
	size_t pos = 0;
	ssize_t n;

	for (;;) {
		n = anntp_readline(cv, line, ANNTP_BUFSIZE);
		if (n <= 0)
			break; /* closed or error */

		/* end of response is a single period */
		if (strcmp(line, ".\r\n") == 0)
			break;

		/* lines starting with .. are dot-stuffed, do a /^\.\././ ;) */
		char* out = line;
		if (line[0] == '.' && line[1] == '.')
			++out;

		size_t len = strlen(out);
		if (pos + len >= maxlen - 1 && maxlen != 0)
			break; /* Say NO to overflows */
		
		memcpy(buf + pos, out, len);
		pos += len;
	}

	ANNTP_FREE(line);
	if (pos < maxlen) buf[pos] = '\0';
	else buf[maxlen - 1] = '\0'; /* null terminate */
	return (ssize_t)pos;
}

void
anntp_overview_free(AnntpOverview* ov)
{
	if (!ov)
		return;

	if (ov->lines) {
		for (size_t i = 0; i < ov->count; i++) {
			if (ov->lines[i])
				ANNTP_FREE(ov->lines[i]);
		}
		ANNTP_FREE(ov->lines);
	}

	ov->lines = NULL;
	ov->count = 0;
}

int
anntp_readdot_cb(AnntpConnection* cv, AnntpLineCb cb, void* extra)
{
	if (!cv || !cb) return ANE_PARAMS;

	char line[ANNTP_BUFSIZE];
	ssize_t n;

	for (;;) {
		n = anntp_readline(cv, line, sizeof(line));
		if (n <= 0)
			return ANE_IO;

		/* logic here is a bit like on anntp_readdot */
		if (strcmp(line, ".\r\n") == 0)
			break;

		char* out = line;
		if (line[0] == '.' && line[1] == '.')
			out++;

		if (cb(out, extra) != 0)
			return ANE_OK; /* user aborted */
	}

	return ANE_OK;
}

/* NOTE: I have a gut feeling this auth mechanism is probably a bit insecure... */
int
anntp_auth(AnntpConnection* cv, const char* user, const char* pass)
{
	/*
	 * NNTP auth:
	 *   C: AUTHINFO USER <user>
	 *   S: 381 (need password) OR 281 (already authenticated) OR error
	 *   C: AUTHINFO PASS <pass>
	 *   S: 281 (success) OR error
	 */

	if (!cv || !user || !pass)
		return ANE_PARAMS;

	char line[ANNTP_BUFSIZE];
	char cmd[ANNTP_BUFSIZE];
	ssize_t n;

	/* send login */
	snprintf(cmd, sizeof(cmd), "AUTHINFO USER %s", user);

	n = anntp_writeline(cv, cmd);
	if (n <= 0)
		return ANE_IO;

	/* read response */
	n = anntp_readline(cv, line, sizeof(line));
	if (n <= 0)
		return ANE_IO;

	/* already authenticated */
	if (strncmp(line, "281", 3) == 0) {
		return ANE_OK; /* it isn't an error to be already authenticated */
	}

	/* must be 381 to continue */
	if (strncmp(line, "381", 3) != 0) {
		return ANE_PROTO; /* that isn't a valid response, probably */
	}

	snprintf(cmd, sizeof(cmd), "AUTHINFO PASS %s", pass);

	n = anntp_writeline(cv, cmd);

	/* probably a good idea to wipe password from stack */
	memset(cmd, 0, sizeof(cmd));

	if (n <= 0)
		return ANE_IO;

	n = anntp_readline(cv, line, sizeof(line));
	if (n <= 0)
		return ANE_IO;

	/* success */
	if (strncmp(line, "281", 3) == 0) {
		return ANE_OK;
	}

	/* failure */
	return ANE_AUTH;
}

AnntpErrCode
anntp_starttls(AnntpConnection* cv)
{
#	ifndef ANNTP_TLS
	return ANE_TLS;
#	endif

	if (!cv || cv->use_tls) /* STARTTLS does not work in an already-TLS conn */
		return ANE_PARAMS;

	ssize_t wr = anntp_writeline(cv, "STARTTLS");
	if (ANNTP_ISERR(wr))
		return ANE_IO;

	char resp[256];
	ssize_t rd = anntp_readline(cv, (char*)resp, 256);
	if (ANNTP_ISERR(rd))
		return ANE_IO;

	int rescod;
	/* Although the response is <Num> <Text>, sscanf stops when the format is
	 * satisfied, so this works and ignores the irrelevant rest. */
	if (sscanf(resp, "%d", &rescod) != 1)
		return ANE_PROTO;

	switch (rescod) {
	case 382:
		/* Upgrade, if it succeds set cv->use_tls, and return the result of the
		 * update even if it failed */
		AnntpErrCode e = _anntp_tls_upgrade(cv);
		if (e == ANE_OK)
			cv->use_tls = true;
		return e;
	case 580:
		return ANE_TLS;
	default:
		return ANE_PROTO;
	}

	return ANE_PROTO;
}

#ifdef ANNTP_TLS
static AnntpErrCode
_anntp_tls_upgrade(AnntpConnection* cv)
{
	if (!cv)
		return ANE_PARAMS;

	/* discard anything buffered before TLS */
	cv->read_pos = 0;
	cv->read_len = 0;

	cv->ssl_ctx = SSL_CTX_new(TLS_client_method());
	if (!cv->ssl_ctx)
		return ANE_TLS;

	/* verify certs */
	SSL_CTX_set_default_verify_paths(cv->ssl_ctx);
	SSL_CTX_set_verify(cv->ssl_ctx, SSL_VERIFY_PEER, NULL);

	cv->ssl = SSL_new(cv->ssl_ctx);
	if (!cv->ssl) {
		SSL_CTX_free(cv->ssl_ctx);
		cv->ssl_ctx = NULL;
		return ANE_TLS;
	}

	SSL_set_fd(cv->ssl, cv->fd);

#if OPENSSL_VERSION_NUMBER >= 0x10100000L
	SSL_set1_host(cv->ssl, cv->host);
#endif

	if (SSL_connect(cv->ssl) <= 0) {
		SSL_free(cv->ssl);
		SSL_CTX_free(cv->ssl_ctx);

		cv->ssl = NULL;
		cv->ssl_ctx = NULL;

		return ANE_TLS;
	}

	cv->use_tls = true;
	return ANE_OK;
}
#endif

/* fill read buffer with data */
static ssize_t
_afillbuf(AnntpConnection* c)
{
	ssize_t n;

#ifdef ANNTP_TLS
	if (c->use_tls && c->ssl)
		n = SSL_read(c->ssl, c->read_buffer, ANNTP_BUFSIZE);
	else
#endif
		n = read(c->fd, c->read_buffer, ANNTP_BUFSIZE);

	if (n > 0) {
		c->read_len = (size_t)n;
		c->read_pos = 0;
		return n;
	}

	c->read_len = 0;

	if (n == 0)
		return 0; /* EOF */

#ifdef ANNTP_TLS
	if (c->use_tls && c->ssl)
		return ANNTP_ENCODEERR(ANE_TLS);
#endif

	return ANNTP_ENCODEERR(ANE_IO);
}

char*
anntp_strerror(AnntpErrCode c)
{
	/* ssize_t-returning functions will report errors in negative */
	if (c < 0)
		c = (AnntpErrCode)(-c); /* "i never said const!" */

	switch (c) {
	case ANE_OK:
		return "<ok>";
	case ANE_PARAMS:
		return "invalid parameters";
	case ANE_TLS:
		return "security (cryptography/TLS) error";
	case ANE_IO:
		return "I/O error";
	case ANE_PROTO:
		return "protocol error, unexpected server response";
	case ANE_AUTH:
		return "authentication failed";

	default:
		return "unknown error";
	}
}

#endif /* ANNTP_IMPLEMENTATION_ONCE */
#endif /* ANNTP_IMPLEMENTATION */

