#!/bin/sh
set -e
javac -d out src/testpilot/*.java
java -cp out testpilot.Main "$@"
