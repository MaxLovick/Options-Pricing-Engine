/* MeshUtils.cpp */

#include <cmath>
#include "MeshUtils.h"
#include "OptionException.h"

namespace Max {
    namespace Options {

        // generates a monotonically increasing vector from start to end with mesh size h
        std::vector<double> GenerateMesh(double start, double end, double h) {
            if (h <= 0.0) {
                throw InvalidParameterException("mesh step size h must be positive");
            }
            if (end < start) {
                throw InvalidParameterException("mesh end must be greater than or equal to start");
            }

            std::vector<double> mesh;
            double eps = h * 1e-9;
            std::size_t count = static_cast<std::size_t>(std::floor((end - start + eps) / h)) + 1;
            mesh.reserve(count);

            for (std::size_t i = 0; i < count; i++) {
                mesh.push_back(start + static_cast<double>(i) * h);
            }

            return mesh;
        }

    }
}
