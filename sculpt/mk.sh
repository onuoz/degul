#!/bin/sh
cd "$(dirname "$0")"
[ lib/mo.o -nt lib/meshoptimizer/src/simplifier.cpp ] 2>/dev/null || { (cd lib && g++ -O3 -march=native -c meshoptimizer/src/simplifier.cpp -o simplifier.o && g++ -O3 -march=native -c meshoptimizer/src/vcacheoptimizer.cpp -o vc.o && g++ -O3 -march=native -c meshoptimizer/src/allocator.cpp -o al.o && g++ -O3 -march=native -c meshoptimizer/src/indexgenerator.cpp -o ig.o && g++ -O3 -march=native -DNDEBUG -c xatlas/source/xatlas/xatlas.cpp -o xatlas.o && ld -r simplifier.o vc.o al.o ig.o xatlas.o -o mo.o); }
g++ -std=c++17 -O3 -march=native -ffast-math -fno-finite-math-only main.cpp lib/mo.o -o sculpt -lpthread 2>&1 | grep -E "error|warning: unused var" | head -30
