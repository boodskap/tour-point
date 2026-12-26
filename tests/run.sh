#!/bin/sh
# Checks that need no hardware. Needs g++.
# The radio messages and the payload formatter are tested in the receiver's repository.
set -e
cd "$(dirname "$0")/.."
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
# The sketch itself, with stand-ins for the board, for sensor_node.h and for the card reader's chip
cp firmware/tour_point/tour_point.ino firmware/tour_point/tour_logic.h firmware/tour_point/card_reader.h firmware/tour_point/config.h firmware/tour_point/sensor_link.h "$out"
cp tests/fake_node/*.h tests/test_sketch.cpp "$out"
g++ -std=c++17 -Wall -Wextra -I"$out" "$out/test_sketch.cpp" -o "$out/sketch"
"$out/sketch"
