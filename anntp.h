/*
 * See LICENSE file or copyright and license details.
 */

#ifndef ANNTP_H
#define ANNTP_H

#include <arpa/inet.h>   /* for inet_ntoa */
#include <netdb.h>       /* for gethostbyname */
#include <netinet/in.h>  /* for struct in_addr */
#include <stddef.h>      /* for size_t */
#include <stdio.h>       /* for fprintf, perror, stderr */
#include <stdlib.h>      /* for malloc, free */
#include <string.h>      /* for memset, memcpy, strdup */
#include <sys/socket.h>  /* for socket */
#include <unistd.h>      /* for close */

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

/*** defs ***/

#define Bool int
#define true 1
#define false 0

typedef unsigned char uchar_t;

enum anntp_state {
	ANS_OFF,
	ANS_CONNECTING,
	ANS_READY,
	ANS_ERROR,
};

typedef enum anntp_state AnntpState;

typedef struct anntp_connection AnntpConnection;

struct anntp_connection {
	int             fd;           /* socket file descriptor */
	AnntpState      state;        /* current connection state */
	Bool            use_tls;      /* whether to use TLS */
	char*           host;         /* hostname string */
	struct hostent* host_he;      /* resolved host entry from gethostbyname/gethostbyaddr */
	struct in_addr  addr;         /* resolved IP address */
	uchar_t         read_buffer[ANNTP_BUFSIZE]; /* read buffer */
	size_t          read_len;     /* current length of data in buffer */
};

ANNTP_API AnntpConnection* anntp_mkconn(const char* host, int port);
ANNTP_API void anntp_freeconn(AnntpConnection* conn);
ANNTP_API int  anntp_connect(AnntpConnection* conn);
ANNTP_API ssize_t anntp_read(AnntpConnection* conn, uchar_t* buf, size_t bufsize);
ANNTP_API ssize_t anntp_write(AnntpConnection* conn, const uchar_t* buf, size_t bufsize);

#endif /* ANNTP_H */

#ifdef ANNTP_IMPLEMENTATION

void
anntp_init(void)
{
	/*
	 * for now, there is nothing to do here...
	 */
}

AnntpConnection*
anntp_mkconn(const char* host, Bool tls)
{
	/* do some initting */
	AnntpConnection* cv = (AnntpConnection*)ANNTP_MALLOC(sizeof(AnntpConnection));
	if (!cv)
		return NULL; /* check errno */

	memset(cv, 0, sizeof(cv));
	cv->host = strdup(host);
	cv->use_tls = tls;
	cv->state = ANS_OFF;

	/* first, we get a nice nonblocking two-way socket over TCP from the kernel... */
	cv->fd = socket(AF_INET, SOCK_STREAM, SOCK_NONBLOCK);
	if (cv->fd < 0) {
		perror("anntp - making connection socket");
		goto cleanup;
	}

	/* now resolve the host name... */
	struct addrinfo hints, *res = NULL;
	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;

	/* look mom! i made go in c! */
	int err = getaddrinfo(host, NULL, &hints, &res);
	if (err != 0) {
		fprintf(stderr, "anntp - cant resolve host `%s': %s", host, gai_strerror(err)); /* if you find whoever made this function of *HELL*, tell him how much i hate him */
		close(cv->fd);
		goto cleanup;
	}

	if (res) {
		struct sockaddr_in* sa = (struct sockaddr_in*)res->ai_addr;
		/* store info */
		memcpy(&cv->host_he->h_addr_list, &sa->sin_addr, sizeof(struct in_addr));
		cv->host_he->h_name = strdup(host);
	}

	freeaddrinfo(res);
	cv->state = ANS_CONNECTING;

	return cv;

cleanup:
	ANNTP_FREE(cv->host);
	ANNTP_FREE(cv);
	return NULL;
}



#endif /* ANNTP_IMPLEMENTATION */

