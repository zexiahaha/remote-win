@echo off

mkdir .\build
pushd .\build
cl -Zi ..\remote.c User32.lib gdi32.lib Ws2_32.lib
popd
