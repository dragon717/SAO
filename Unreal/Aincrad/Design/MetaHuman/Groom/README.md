# Hair

Run from this directory with Python, NumPy, SciPy and Pillow installed.

    python3 groom.py /path/to/Design/MetaHuman/Forge

For optional plain clay head inspections, build render.cpp for the architecture used by Python, then pass --preview.

    clang++ -std=c++17 -shared -O3 render.cpp -o render.so
    python3 groom.py /path/to/Design/MetaHuman/Forge --preview

The local Python 3.7 runs under Rosetta, so use -arch x86_64 here. The C++17 runtime only needs Hair.h next to Performance.h and the two generated binary files. Pass true at conversational distance. Texture U measures the distance across each strand in metres and V runs along it. Use two-sided opaque rendering. Head inspections use solid placeholder skin, including eye meshes, with no material maps. No external art has been incorporated.
