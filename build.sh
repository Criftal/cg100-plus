#!/usr/bin/env bash
# ./build.sh <addin-folder> [extra fxsdk args]     e.g. ./build.sh demo
# Run on the Threadripper. Builds <folder>/<Name>.g3a.
set -e
export PATH=$HOME/dev/cgdoom-cg100/toolchain/bin:$PATH
cd "$(dirname "$0")/${1:?usage: ./build.sh <addin-folder>}"
shift
fxsdk build-cg "$@"
ls -la *.g3a
