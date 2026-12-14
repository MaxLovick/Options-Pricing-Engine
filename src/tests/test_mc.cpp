/* test_mc.cpp */

#include <cmath>
#include <iomanip>
#include <iostream>
#include <string>
#include <utility>
#include <vector>
#include "../core/EuropeanOption.h"
#include "../core/MonteCarloPricer.h"
#include "../core/MonteCarloStatistics.h"
#include "../core/OptionException.h"
#include "../core/ParameterMatrix.h"

using Max::Options::EuropeanOption;
using Max::Options::MCResult;
using Max::Options::MonteCarloPricer;
using Max::Options::MonteCarloStatistics;
using Max::Options::OptionException;
using Max::Options::OptionParameter;
using Max::Options::ParameterMatrix;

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
    std::cout << std::fixed << std::setprecision(5);
    bool allPassed = true;

    std::cout << "=== Testing MonteCarloStatistics and MonteCarloPricer ===" << std::endl;

    // 1. Unit tests for MonteCarloStatistics on known data
    std::vector<double> samplePayoffs = { 2.0, 4.0, 4.0, 4.0, 5.0, 5.0, 7.0, 9.0 };
    MonteCarloStatistics zeroRateStats(0.0, 1.0);
    allPassed &= CheckNear("MCStatistics Mean (r=0)", zeroRateStats.Mean(samplePayoffs), 5.0, 1e-12);
    // sample variance = 32 / 7 -> sample SD = sqrt(32 / 7)
    double expectedSd = std::sqrt(32.0 / 7.0);
    double expectedSe = expectedSd / std::sqrt(8.0);
    allPassed &= CheckNear("MCStatistics SD (r=0)", zeroRateStats.StandardDeviation(samplePayoffs), expectedSd, 1e-12);
    allPassed &= CheckNear("MCStatistics SE (r=0)", zeroRateStats.StandardError(samplePayoffs), expectedSe, 1e-12);

    // verify discounting with non-zero r and T
    double r = 0.08;
    double T = 0.5;
    double disc = std::exp(-r * T);
    MonteCarloStatistics discStats(r, T);
    allPassed &= CheckNear("MCStatistics Discounted SD", discStats.StandardDeviation(samplePayoffs), expectedSd * disc, 1e-12);
    std::pair<double, double> ci = discStats.ConfidenceInterval95(samplePayoffs);
    allPassed &= CheckNear("MCStatistics 95% CI width", ci.second - ci.first, 2.0 * 1.96 * expectedSe * disc, 1e-12);

    // 2. MonteCarloPricer vs exact Black-Scholes on Benchmarks 1 and 2 (Call and Put)
    MonteCarloPricer pricer(100, 100000, 42);

    std::vector<EuropeanOption> cases;
    cases.push_back(EuropeanOption(60.0,  65.0,  0.25, 0.08, 0.30, "C"));
    cases.push_back(EuropeanOption(60.0,  65.0,  0.25, 0.08, 0.30, "P"));
    cases.push_back(EuropeanOption(100.0, 100.0, 1.00, 0.00, 0.20, "C"));
    cases.push_back(EuropeanOption(100.0, 100.0, 1.00, 0.00, 0.20, "P"));

    for (std::size_t i = 0; i < cases.size(); i++) {
        double exact = cases[i].Price();
        MCResult res = pricer.Simulate(cases[i]);
        double err = std::fabs(res.price - exact);
        double bound = 3.5 * res.se;

        if (err > bound) {
            std::cerr << "[FAIL] Case " << (i + 1) << " MC price outside 3.5*SE: MC="
                      << res.price << ", exact=" << exact << ", SE=" << res.se << std::endl;
            allPassed = false;
        }
        else {
            std::cout << "[PASS] Case " << (i + 1) << " (" << cases[i].OptionType()
                      << "): MC=" << res.price << ", Exact=" << exact
                      << ", Err=" << err << ", SD=" << res.sd
                      << ", SE=" << res.se << ", OriginHits=" << res.originHits << std::endl;
        }
    }

    // 3. Verify SE decays at O(1 / sqrt(M)): 4x simulations -> ~0.5x SE
    MonteCarloPricer smallPricer(50, 10000, 123);
    MonteCarloPricer largePricer(50, 40000, 123);
    MCResult smallRes = smallPricer.Simulate(cases[0]);
    MCResult largeRes = largePricer.Simulate(cases[0]);
    double seRatio = largeRes.se / smallRes.se;
    allPassed &= CheckNear("SE O(1/sqrt(M)) scaling ratio (4x paths -> ~0.5)", seRatio, 0.5, 0.05);

    // 4. Verify SimulateMatrix works with ParameterMatrix
    std::vector<OptionParameter> cols = {
        OptionParameter::Spot, OptionParameter::Strike, OptionParameter::Expiry,
        OptionParameter::Rate, OptionParameter::Volatility, OptionParameter::Carry
    };
    ParameterMatrix matrix(cols, {
        { 60.0,  65.0,  0.25, 0.08, 0.30, 0.08 },
        { 100.0, 100.0, 1.00, 0.00, 0.20, 0.00 }
    });
    MonteCarloPricer matrixMc(50, 20000, 7);
    std::vector<MCResult> matrixResults = matrixMc.SimulateMatrix(EuropeanOption(), matrix);
    if (matrixResults.size() != 2 || matrixResults[0].price <= 0.0 || matrixResults[1].price <= 0.0) {
        std::cerr << "[FAIL] SimulateMatrix returned unexpected results" << std::endl;
        allPassed = false;
    }
    else {
        std::cout << "[PASS] SimulateMatrix priced " << matrixResults.size() << " rows." << std::endl;
    }

    // 5. Exception checks
    bool caughtBadSim = false;
    try {
        MonteCarloPricer bad(100, 1);
    }
    catch (const OptionException&) {
        caughtBadSim = true;
    }
    if (!caughtBadSim) {
        std::cerr << "[FAIL] Expected OptionException for simulations < 2" << std::endl;
        allPassed = false;
    }

    if (allPassed) {
        std::cout << "All Monte Carlo tests passed." << std::endl;
        return 0;
    }
    return 1;
}
