@echo off
set "CC=C:\raylib\w64devkit\bin\gcc.exe"
"%CC%" src\main.c -o game.exe -Ilib -Llib -lraylib -lopengl32 -lgdi32 -lwinmm -lshlwapi -lpthread
if %errorlevel% equ 0 (
    echo Build Succeeded.
    game.exe
) else (
    echo Build Failed.
)
pause