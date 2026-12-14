/* test_european.cpp */

#include <cmath>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>
#include "../core/EuropeanOption.h"
#include "../core/OptionException.h"
#include "../core/OptionMatrixPricer.h"
#include "../core/ParameterMatrixGenerator.h"

using Max::Options::EuropeanOption;
using Max::Options::MeshMatrixGenerator;
using Max::Options::OptionException;
using Max::Options::OptionMatrixPricer;
using Max::Options::OptionParameter;

// helper to assert two doubles agree within tolerance
static bool CheckNear(const std::string& label, double actual, double expected, double tol) {
    double err = std::fabs(actual - expected);
    if (err > tol) {
        std::cerr << "[FAIL] " << label << ": actual=" << actual
                  << ", expected=" << expected << ", err=" << err
                  << " (tol=" << tol << ")" << std::endl;
        return false;
    }
    std::cout << "[PASS] " << label << ": " << actual << " (expected " << expected << ")" << std::endl;
    return true;
}

int main() {
    std::cout << std::fixed << std::setprecision(6);
    bool allPassed = true;

    std::cout << "=== Testing EuropeanOption Pricing, Parity, and Greeks ===" << std::endl;

    // 1. Exact Black-Scholes call and put benchmarks (stock options, b = r)
    std::vector<EuropeanOption> benchmarks;
    benchmarks.push_back(EuropeanOption(60.0,  65.0,  0.25, 0.08, 0.30, "C"));
    benchmarks.push_back(EuropeanOption(100.0, 100.0, 1.00, 0.00, 0.20, "C"));
    benchmarks.push_back(EuropeanOption(5.0,   10.0,  1.00, 0.12, 0.50, "C"));
    benchmarks.push_back(EuropeanOption(100.0, 100.0, 30.0, 0.08, 0.30, "C"));

    double expectedCalls[4] = { 2.13337, 7.96557, 0.204058, 92.17570 };
    double expectedPuts[4]  = { 5.84628, 7.96557, 4.07326,  1.24750  };

    for (std::size_t i = 0; i < benchmarks.size(); i++) {
        EuropeanOption opt = benchmarks[i];
        double callPrice = opt.Price();
        opt.Toggle();
        double putPrice = opt.Price();

        std::string idx = std::to_string(i + 1);
        allPassed &= CheckNear("Benchmark " + idx + " Call", callPrice, expectedCalls[i], 1e-4);
        allPassed &= CheckNear("Benchmark " + idx + " Put",  putPrice,  expectedPuts[i],  1e-4);

        // 2. Put-call parity (both approaches)
        double parityPut = benchmarks[i].ParityPrice();
        double parityCall = opt.ParityPrice();
        allPassed &= CheckNear("Benchmark " + idx + " Parity Put",  parityPut,  putPrice,  1e-9);
        allPassed &= CheckNear("Benchmark " + idx + " Parity Call", parityCall, callPrice, 1e-9);

        if (!benchmarks[i].SatisfiesParity(callPrice, putPrice) ||
            benchmarks[i].SatisfiesParity(callPrice, putPrice + 0.50)) {
            std::cerr << "[FAIL] Put-call parity check failed on Benchmark " << idx << std::endl;
            allPassed = false;
        }
    }

    // 3. Exact Greeks on a futures option (b = 0)
    EuropeanOption futuresCall(105.0, 100.0, 0.5, 0.1, 0.36, 0.0, "C");
    EuropeanOption futuresPut(105.0, 100.0, 0.5, 0.1, 0.36, 0.0, "P");

    allPassed &= CheckNear("Futures Call Delta", futuresCall.Delta(),  0.594629, 1e-4);
    allPassed &= CheckNear("Futures Put Delta",  futuresPut.Delta(),  -0.356601, 1e-4);
    allPassed &= CheckNear("Futures Gamma",      futuresCall.Gamma(),  0.013494, 1e-4);
    allPassed &= CheckNear("Futures Call/Put Gamma equality", futuresCall.Gamma(), futuresPut.Gamma(), 1e-12);
    allPassed &= CheckNear("Futures Call/Put Vega equality",  futuresCall.Vega(),  futuresPut.Vega(),  1e-12);

    // 4. Divided-difference Greeks vs exact sensitivities
    allPassed &= CheckNear("ApproxDelta (h=1e-4)", futuresCall.ApproxDelta(1e-4), futuresCall.Delta(), 1e-8);
    allPassed &= CheckNear("ApproxGamma (h=1e-2)", futuresCall.ApproxGamma(1e-2), futuresCall.Gamma(), 1e-8);

    // 5. Spot mesh monotonicity via MeshMatrixGenerator and OptionMatrixPricer
    OptionMatrixPricer pricer(1e-3);
    std::vector<OptionParameter> cols = {
        OptionParameter::Spot, OptionParameter::Strike, OptionParameter::Expiry,
        OptionParameter::Rate, OptionParameter::Volatility, OptionParameter::Carry
    };
    std::vector<double> baseRow = { 60.0, 65.0, 0.25, 0.08, 0.30, 0.08 };
    MeshMatrixGenerator spotGen(cols, baseRow, OptionParameter::Spot, 10.0, 50.0, 1.0);
    std::vector<double> callCurve = pricer.Price(benchmarks[0], spotGen);
    if (callCurve.size() != 41) {
        std::cerr << "[FAIL] Expected 41 mesh points, got " << callCurve.size() << std::endl;
        allPassed = false;
    }
    for (std::size_t i = 1; i < callCurve.size(); i++) {
        if (callCurve[i] < callCurve[i - 1]) {
            std::cerr << "[FAIL] Call price curve should be non-decreasing in spot S" << std::endl;
            allPassed = false;
            break;
        }
    }

    // 6. Exception handling checks
    bool caughtBadType = false;
    try {
        EuropeanOption invalid(100.0, 100.0, 1.0, 0.05, 0.20, "X");
    }
    catch (const OptionException&) {
        caughtBadType = true;
    }
    if (!caughtBadType) {
        std::cerr << "[FAIL] Expected OptionException for invalid option type" << std::endl;
        allPassed = false;
    }

    bool caughtBadExpiry = false;
    try {
        EuropeanOption invalid(100.0, 100.0, -1.0, 0.05, 0.20, "C");
    }
    catch (const OptionException&) {
        caughtBadExpiry = true;
    }
    if (!caughtBadExpiry) {
        std::cerr << "[FAIL] Expected OptionException for non-positive expiry" << std::endl;
        allPassed = false;
    }

    if (allPassed) {
        std::cout << "All EuropeanOption tests passed." << std::endl;
        return 0;
    }
    return 1;
}
