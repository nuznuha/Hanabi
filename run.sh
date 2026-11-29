#!/bin/bash

# Compile every .cpp file of the project, then run it if there were no errors
g++ main.cpp scene_manager.cpp festival.cpp -o HANABI.exe -lfreeglut -lopengl32 -lglu32

if [ $? -eq 0 ]; then
    ./HANABI.exe
fi
