#!/bin/sh
set -e
javac -d out src/testpilot/*.java tests/testpilot/*.java
java -cp out testpilot.AppTest
