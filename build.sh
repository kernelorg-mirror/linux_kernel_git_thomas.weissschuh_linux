#!/bin/bash

set -e

(
	cd out/vng && make -j10 $@
)

(
	cd out/allnoconfig && make -j10 $@
)
