#!/bin/sh
set -eu

# ----------------------------
# Build
# ----------------------------
echo "> building tests..."

make -B

echo "> build OK"
echo ""

export NNTP_HOST="${NNTP_HOST:-news.eternal-september.org}"
export NNTP_PORT_PLAIN="${NNTP_PORT_PLAIN:-119}"
export NNTP_PORT_TLS="${NNTP_PORT_TLS:-563}"
export NNTP_GROUP="${NNTP_GROUP:-eternal-september.talk}"

echo "> running tests..."
echo "  HOST: $NNTP_HOST"
echo "  GROUP: $NNTP_GROUP"
echo ""

./tests
EXIT_CODE=$?

echo ""
if [ $EXIT_CODE -eq 0 ]; then
	echo "> all tests passed"
else
	echo "> tests failed"
fi

exit $EXIT_CODE

