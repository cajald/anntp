/**
 ** anntp v0.1.0dev - public-domain nntp client implementation in C - by Mario Rosell an contributors
 **                   THE SOFTWARE IS PROVIDED ``AS IS'', WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED.
 **                     use at your own risk.
 ** 	#include ...
 **
 ** Add:
 ** 	#define ANNTP_IMPLEMENTATION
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
 ** - This library is low level (higher-level wrappers coming soon, but don't expect a lot, this is by design).
 ** - This library has and will always have a limited API by design.
 ** - This library is in development, everything can change fast.
 ** - This library doesn't work in Windows, and I doubt it will be easy to port...
 ** + This library is small, relatively readable to be networked C, and hackable.
 ** + This library is minimalist.
 ** + This library is very easy to use.
 ** + This library has good error handling.
 ** + This library uses idiomatic C.
 ** + This library exists, which makes it one of the first exclusively-NNTP libraries.
 ** + Technically, this library is capable of doing everything (although it can be tedious!).
 **
 ** The model is based on connections, which are basically client-server, command-response abstractions. The rest is
 ** pretty straight forward.
 **
 ** LICENSE
 **   See the ./LICENSE file on the distribution (or click the LICENSE link on the Git viewer) to see copyright info.
 **   Exclusively CC0, so cool :).
 **
 ** CONTRIBUTORS
 ** - Mario Rosell <mario@mariorosell.es>	Most things
 **
 ** TODOS:
 **   See the TODOS file.
 **/

#ifndef ANNTP_H
#define ANNTP_H

#include <arpa/inet.h>   /* for inet_ntoa, inet_ntop */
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

#ifndef ANNTP_BUFSIZE
#       define ANNTP_BUFSIZE 0x1000
#endif

#ifndef ANNTP_API
#       define ANNTP_API extern
#endif

#ifndef ANNTP_STRDUP
#	if (defined(__GNUC__) && defined(_GNU_SOURCE)) || (defined(_POSIX_C_SOURCE) && _POSIX_C_SOURCE >= 200809L)
#		define ANNTP_STRDUP strdup
#	else
#		define ANNTP_STRDUP ______anntp__NC__strdup______
char*
______anntp__NC__strdup______(const char* s) {
	size_t len = strlen(s) + 1;
	char* p = (char*)malloc(len);
	if (p) memcpy(p, s, len);
	return p;
}
#	endif
#endif

/*** defs ***/

#define Bool int
#define true 1
#define false 0
#define ANNTPE(e) (-(ssize_t)(e))
#define ANNTP_ISERR(x) ((x) < 0)
#define ANNTP_CODE(x) ((AnntpErrCode)(-(x)))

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
#ifdef ANNTP_TLS
	SSL*            ssl;          /* TLS session */
#endif
};

struct anntp_group {
	char* name;
	AnntpArticleNumber first;
	AnntpArticleNumber last;
	long count;
	char mode; /* y for posting allowed, n for no posting allowed, m for moderated */
};

struct anntp_article {
	AnntpArticleNumber n;
	char*              id;
	char*              from;
	char*              date;
	char*              body;
	char*              subject;
};

typedef struct anntp_connection AnntpConnection;
typedef struct anntp_article AnntpArticle;
typedef struct anntp_group AnntpGroup;

typedef int (*AnntpLineCb)(const char* line, void* extra);

/*** function declarations ***/

ANNTP_API void             anntp_init(void);
ANNTP_API AnntpConnection* anntp_mkconn(const char* host, const char* port, Bool tls);
ANNTP_API void             anntp_freeconn(AnntpConnection* conn);
ANNTP_API ssize_t          anntp_read(AnntpConnection* conn, uchar_t* buf, size_t bufsize);
ANNTP_API ssize_t          anntp_write(AnntpConnection* conn, const uchar_t* buf, size_t bufsize);
ANNTP_API ssize_t          anntp_write_all(AnntpConnection* conn, const uchar_t* buf, size_t bufsize);
ANNTP_API int              anntp_group(AnntpConnection* conn, const char* groupname, AnntpGroup* out);
ANNTP_API ssize_t          anntp_list(AnntpConnection* conn, AnntpGroup** out_groups);
ANNTP_API ssize_t          anntp_article(AnntpConnection* conn, AnntpArticleNumber n, AnntpArticle* out_art);
ANNTP_API ssize_t          anntp_writeline(AnntpConnection* conn, const char* buf);
ANNTP_API ssize_t          anntp_readline(AnntpConnection* conn, char* buf, size_t maxlen);
ANNTP_API void             anntp_free_article(AnntpArticle* a);
ANNTP_API void             anntp_free_groups(AnntpGroup* gs, size_t count);
ANNTP_API ssize_t          anntp_readdot(AnntpConnection* conn, char* buf, size_t maxlen);
ANNTP_API int              anntp_readdot_cb(AnntpConnection* conn, AnntpLineCb cb, void* extra);
ANNTP_API int              anntp_auth(AnntpConnection* conn, const char* login, const char* password);
ANNTP_API char*            anntp_strerror(AnntpErrCode err);

#endif /* ANNTP_H */

#ifdef ANNTP_IMPLEMENTATION

static ssize_t _afillbuf(AnntpConnection* c);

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
		perror("anntp - making socket");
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
		fprintf(stderr, "anntp - cant resolve host `%s': %s\n", host, gai_strerror(err));
		goto cleanup;
	}

	struct sockaddr_in* sa = (struct sockaddr_in*)res->ai_addr;
	cv->addr = sa->sin_addr;

	if (connect(cv->fd, (struct sockaddr*)sa, sizeof(*sa)) < 0) {
		perror("anntp - connect failed");
		goto cleanup_addr;
	}

	cv->state = ANS_CONNECTING;

#ifdef ANNTP_TLS
	if (tls) {
		SSL_CTX* ctx = SSL_CTX_new(TLS_client_method());
		if (!ctx) goto cleanup_addr;

		cv->ssl = SSL_new(ctx);
		if (!cv->ssl) goto cleanup_addr;

		SSL_set_fd(cv->ssl, cv->fd);
		if (SSL_connect(cv->ssl) <= 0) {
			SSL_free(cv->ssl);
			cv->ssl = NULL;
			goto cleanup_addr;
		}

		SSL_CTX_free(ctx);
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
anntp_freeconn(AnntpConnection* cv)
{
	if (!cv) return;

#ifdef ANNTP_TLS
	if (cv->ssl) {
		SSL_shutdown(cv->ssl);
		SSL_free(cv->ssl);
	}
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

	/* expect a 221 for OK */
	if (strncmp(line, "211", 3) != 0)
		return ANE_PROTO;

	int count;
	int first, last;
	char mode;	
	char name[128];

	/* validate */
	if (sscanf(line, "211 %d %d %d %127s", &count, &first, &last, name) != 4)
		return ANE_PROTO; /* malformed line */

	strncpy(name, group, sizeof(name)-1);

	out->name = ANNTP_STRDUP(name);
	if (!out->name)
		return ANE_IO;

	out->first = (AnntpArticleNumber)first;
	out->last = (AnntpArticleNumber)last;
	out->count = (long)count;

	out->mode = '?'; /* we can't really know the status of a group without LIST ACTIVE */

	return ANE_OK;
}

ssize_t
anntp_list(AnntpConnection* cv, AnntpGroup** out_groups)
{
	if (!cv || !out_groups) return ANNTPE(ANE_PARAMS);

	size_t count = 0;
	*out_groups = NULL;

	if (anntp_writeline(cv, "LIST ACTIVE") <= 0)
		return ANNTPE(ANE_IO);

	char line[ANNTP_BUFSIZE];

	if (anntp_readline(cv, line, sizeof(line)) <= 0)
		return ANNTPE(ANE_IO);

	size_t cap = 16;
	AnntpGroup* groups = (AnntpGroup*)ANNTP_MALLOC(cap * sizeof(AnntpGroup));
	if (!groups)
		return ANNTPE(ANE_IO);

	for (;;) {
		ssize_t n = anntp_readline(cv, line, sizeof(line));
		if (n <= 0)
			goto fail;

		if (strncmp(line, ".\r\n", 3) == 0)
			break;

		char name[256] = {0};
		long last = 0, first = 0;
		char mode = '?';

		if (sscanf(line, "%255s %ld %ld %c", name, &last, &first, &mode) != 4)
			continue;

		if (count >= cap) {
			cap *= 2;
			AnntpGroup* tmp = (AnntpGroup*)realloc(groups, cap * sizeof(AnntpGroup));
			if (!tmp)
				goto fail;
			groups = tmp;
		}

		groups[count].name = ANNTP_STRDUP(name);
		if (!groups[count].name)
			goto fail;

		groups[count].first = (AnntpArticleNumber)first;
		groups[count].last = (AnntpArticleNumber)last;
		groups[count].mode = mode;

		count++;
	}

	*out_groups = groups;
	return (ssize_t)count;

fail:
	if (groups) {
		for (size_t i = 0; i < count; i++) {
			if (groups[i].name)
				ANNTP_FREE(groups[i].name);
		}
		ANNTP_FREE(groups);
	}
	return ANNTPE(ANE_IO);
}

struct __ArticleStream {
    AnntpArticle* out;
    char* body;
    size_t len;
    size_t cap;
    Bool headers_done;
};

static int
_article_line_cb(const char* line, void* extra)
{
	struct __ArticleStream* s = (struct __ArticleStream*)extra;

	if (!s->headers_done) {
		if (line[0] == '\0') {  /* blank line is end of headers */
			s->headers_done = true;
			return 0;
		}

		if (strncmp(line, "From:", 5) == 0 && !s->out->from)
			s->out->from = ANNTP_STRDUP(line + 5);
		else if (strncmp(line, "Date:", 5) == 0 && !s->out->date)
			s->out->date = ANNTP_STRDUP(line + 5);
		else if (strncmp(line, "Subject:", 8) == 0 && !s->out->subject)
			s->out->subject = ANNTP_STRDUP(line + 8);
		return 0;
	}

	size_t line_len = strlen(line);
	if (s->len + line_len + 2 >= s->cap) {
		s->cap *= 2;
		char* tmp = (char*)realloc(s->body, s->cap);
		if (!tmp) return 1; /* stop on OOM */
		s->body = tmp;
	}

	memcpy(s->body + s->len, line, line_len);
	s->len += line_len;
	s->body[s->len++] = '\r';
	s->body[s->len++] = '\n';

	return 0;
}

ssize_t
anntp_article(AnntpConnection* cv, AnntpArticleNumber n, AnntpArticle* out)
{
	if (!cv || !out)
		return ANNTPE(ANE_PARAMS);

	char cmd[128];
	char line[ANNTP_BUFSIZE];

	snprintf(cmd, sizeof(cmd), "ARTICLE %ld", (long)n);

	if (anntp_writeline(cv, cmd) <= 0)
		return ANNTPE(ANE_IO);

	if (anntp_readline(cv, line, sizeof(line)) <= 0)
		return ANNTPE(ANE_IO);

	if (strncmp(line, "220", 3) != 0)
		return ANNTPE(ANE_PROTO);

	long num = 0;
	char msgid[256] = {0};
	sscanf(line, "220 %ld %255s", &num, msgid);

	/* init out */
	out->n = (AnntpArticleNumber)num;
	out->id = ANNTP_STRDUP(msgid);
	out->from = NULL;
	out->date = NULL;
	out->body = NULL;

	if (!out->id)
		return ANNTPE(ANE_IO);

	/* setup streamer */
	struct __ArticleStream stream;
	stream.out = out;
	stream.cap = ANNTP_BUFSIZE;
	stream.len = 0;
	stream.headers_done = false;
	stream.body = (char*)ANNTP_MALLOC(stream.cap);
	if (!stream.body)
		return ANNTPE(ANE_IO);

	ssize_t ret = anntp_readdot_cb(cv, _article_line_cb, &stream);
	if (ret < 0) {
		ANNTP_FREE(stream.body);
		return ret;
	}

	/* finalize body */
	if (stream.len > 0) {
		stream.body[stream.len] = '\0';
		out->body = stream.body;
	} else {
		ANNTP_FREE(stream.body);
		out->body = NULL;
	}

	return stream.len;
}

ssize_t
anntp_read(AnntpConnection* cv, uchar_t* buf, size_t len)
{
	if (!cv || !buf) return ANNTPE(ANE_PARAMS);

#ifdef ANNTP_TLS
	if (cv->use_tls && cv->ssl) {
		int n = SSL_read(cv->ssl, buf, (int)len);
		return (n <= 0) ? ANNTPE(ANE_TLS) : n;
	}
#endif

	ssize_t n = read(cv->fd, buf, len);
	return (n < 0) ? ANNTPE(ANE_IO) : n;
}

ssize_t
anntp_write(AnntpConnection* cv, const uchar_t* buf, size_t len)
{
	if (!cv || !buf) return ANNTPE(ANE_PARAMS);

#ifdef ANNTP_TLS
	if (cv->use_tls && cv->ssl) {
		int n = SSL_write(cv->ssl, buf, (int)len);
		return (n <= 0) ? ANNTPE(ANE_TLS) : n;
	}
#endif

	ssize_t n = write(cv->fd, buf, (int)len);
	return (n < 0) ? ANNTPE(ANE_IO) : n;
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
	if (!cv || !buf || maxlen == 0) return ANNTPE(ANE_PARAMS);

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
	if (!cv || !line) return -1;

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

	size_t pos = 0;
	char* line = (char*)ANNTP_MALLOC(ANNTP_BUFSIZE);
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
	buf[pos] = '\0';
	return (ssize_t)pos;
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
		return ANNTPE(ANE_TLS);
#endif

	return ANNTPE(ANE_IO);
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

void
anntp_free_article(AnntpArticle* a)
{
	if (!a)         return;
	if (a->id)      { ANNTP_FREE(a->id); a->id = NULL; }
	if (a->from)    { ANNTP_FREE(a->from); a->from = NULL; }
	if (a->date)    { ANNTP_FREE(a->date); a->date = NULL; }
	if (a->body)    { ANNTP_FREE(a->body); a->body = NULL; }
	if (a->subject) { ANNTP_FREE(a->subject); a->subject = NULL; }
}

void
anntp_free_groups(AnntpGroup* groups, size_t count)
{
	if (!groups) return;

	for (size_t i = 0; i < count; i++) {
		if (groups[i].name) {
			ANNTP_FREE(groups[i].name);
			groups[i].name = NULL;
		}
	}

	ANNTP_FREE(groups);
}


#endif /* ANNTP_IMPLEMENTATION */

