@echo off

cl /O2 /Fe:bin/iconvert.exe /Fd:bin/ /Fo:bin/obj/ /MD /std:c++20 /diagnostics:column src\*.cpp