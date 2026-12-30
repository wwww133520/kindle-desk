#!/bin/sh
# Name: Kindle Desk V36
# Independent desk36 entry. On first start it copies missing data from the
# sibling desk35 directory read-only (fallback desk342). The shared lock keeps
# only one Desk instance running; the V35.1 entry remains untouched.
cd /mnt/us/documents/desk36 || exit 1
if [ "$1" != --run ]; then
 nohup setsid /bin/sh /mnt/us/documents/kindle_desk36.sh --run </dev/null >>/mnt/us/desk36.log 2>&1 &
 exit 0
fi
sleep 2
date
exec ./clock
