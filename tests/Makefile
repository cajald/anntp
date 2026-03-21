CFLAGS=		-Wall -Wextra -O0 -std=c99 -Wall -Werror -pipe
CPPFLAGS=	-I../ -DANNTP_TLS
PROG=		tests
CFILES=		test.c
OFILES=		${CFILES:.c=.o}
LIBS!=		pkgconf --libs openssl
LDFLAGS=	${LIBS}

.SUFFIXES: .c .o

.c.o:
	${CC} ${CFLAGS} ${CPPFLAGS} -c $< -o $@

${PROG}:	${OFILES}
	${CC} ${OFILES} -o $@ ${LDFLAGS}

.PHONY: all clean

all:		${PROG}

clean:
	rm -f ${PROG} ${OFILES}

