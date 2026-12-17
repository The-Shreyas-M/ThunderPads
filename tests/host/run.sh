#!/bin/sh
cd "$(dirname "$0")" && gcc -Wall -o test_pad_core.exe test_pad_core.c ../../firmware/components/pad_core/pad_core.c ../../firmware/components/drum_synth/drum_synth.c -I../../firmware/components/pad_core/include -I../../firmware/components/drum_synth/include -lm && ./test_pad_core.exe
