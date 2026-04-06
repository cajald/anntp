#!/bin/sh
#
# run-tests.sh -- test runner
#

if ! [ -f "./tests" ]; then
	make
fi

LOGIN="$1"
PASS="$2"

NNTP_USER="$LOGIN" NNTP_PASS="$PASS" ./tests

