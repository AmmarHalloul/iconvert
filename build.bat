@echo off

cl /Zi /Od /Fe:bin/iconvert_debug.exe /Fd:bin/ /Fo:bin/obj/ /MD /std:c++20 /diagnostics:column src\*.cpp %libs% /link /debug:full 