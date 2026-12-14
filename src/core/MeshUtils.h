/* MeshUtils.h */

#ifndef MESHUTILS_H
#define MESHUTILS_H

#include <vector>

namespace Max {
    namespace Options {

        // global function that generates a mesh array of doubles separated by step size h
        std::vector<double> GenerateMesh(double start, double end, double h);

    }
}

#endif
