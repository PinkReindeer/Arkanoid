@echo off

REM del *.pdb

set COMMON_FLAGS=/Od /FC /W2 /Z7 /EHsc /wd4996 /nologo /MD
set BUILD_FLAGS=%COMMON_FLAGS%  /link

cl main.c /std:c++latest /Iraylib %BUILD_FLAGS% raylib.lib Shell32.lib user32.lib gdi32.lib msvcrt.lib winmm.lib

REM del *.ilk
del *.obj
