/* test_perpetual.cpp */

#include <cmath>
#include <iomanip>
#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include "../core/AmericanOption.h"
#include "../core/EuropeanOption.h"
#include "../core/Option.h"
#include "../core/OptionException.h"
#include "../core/PerpetualAmericanOption.h"

using Max::Options::AmericanOption;
using Max::Options::EuropeanOption;
using Max::Options::Option;
using Max::Options::OptionException;
using Max::Options::OptionParameter;
using Max::Options::PerpetualAmericanOption;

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

    std::cout << "=== Testing PerpetualAmericanOption and AmericanOption ===" << std::endl;

    // 1. Exact Perpetual American option benchmark: K=100, sig=0.1, r=0.1, b=0.02, S=110
    PerpetualAmericanOption perpCall(110.0, 100.0, 0.1, 0.1, 0.02, "C");
    PerpetualAmericanOption perpPut(110.0, 100.0, 0.1, 0.1, 0.02, "P");

    allPassed &= CheckNear("Perpetual American Call", perpCall.Price(), 18.50350, 1e-4);
    allPassed &= CheckNear("Perpetual American Put",  perpPut.Price(),   3.03106, 1e-4);

    // inherited divided-difference sensitivities from Option base class
    allPassed &= CheckNear("Perpetual Call Delta", perpCall.Delta(), 0.54114, 1e-3);
    allPassed &= CheckNear("Perpetual Call Gamma", perpCall.Gamma(), 0.01091, 1e-3);

    // perpetual option must reject Expiry parameter
    bool caughtExpiry = false;
    try {
        perpCall.SetParameter(OptionParameter::Expiry, 1.0);
    }
    catch (const OptionException&) {
        caughtExpiry = true;
    }
    if (!caughtExpiry) {
        std::cerr << "[FAIL] Expected OptionException when setting Expiry on PerpetualAmericanOption" << std::endl;
        allPassed = false;
    }

    // 2. Finite-expiry AmericanOption (CRR binomial tree) vs EuropeanOption
    // For a non-dividend-paying stock call (b = r > 0), early exercise is never optimal
    EuropeanOption euroCall(60.0, 65.0, 0.25, 0.08, 0.30, "C");
    AmericanOption amerCall(60.0, 65.0, 0.25, 0.08, 0.30, "C", 400);
    allPassed &= CheckNear("American Call (no div) == European Call", amerCall.Price(), euroCall.Price(), 5e-3);

    // For an American Put with positive interest rate r > 0, early exercise adds positive value
    EuropeanOption euroPut(60.0, 65.0, 0.25, 0.08, 0.30, "P");
    AmericanOption amerPut(60.0, 65.0, 0.25, 0.08, 0.30, "P", 400);
    if (amerPut.Price() <= euroPut.Price()) {
        std::cerr << "[FAIL] Expected American Put (" << amerPut.Price()
                  << ") > European Put (" << euroPut.Price() << ")" << std::endl;
        allPassed = false;
    }
    else {
        std::cout << "[PASS] American Put early exercise premium: "
                  << (amerPut.Price() - euroPut.Price()) << std::endl;
    }

    // For a dividend-paying call (b = r - q < r), early exercise can be optimal
    EuropeanOption euroDivCall(110.0, 100.0, 1.0, 0.05, 0.20, -0.05, "C");
    AmericanOption amerDivCall(110.0, 100.0, 1.0, 0.05, 0.20, -0.05, "C", 400);
    if (amerDivCall.Price() <= euroDivCall.Price()) {
        std::cerr << "[FAIL] Expected dividend-paying American Call > European Call" << std::endl;
        allPassed = false;
    }
    else {
        std::cout << "[PASS] Dividend-paying American Call early exercise premium: "
                  << (amerDivCall.Price() - euroDivCall.Price()) << std::endl;
    }

    // 3. Polymorphic Option hierarchy check (Option -> European, American, PerpetualAmerican)
    std::vector<std::unique_ptr<Option>> options;
    options.push_back(euroCall.Clone());
    options.push_back(amerPut.Clone());
    options.push_back(perpCall.Clone());

    for (std::size_t i = 0; i < options.size(); i++) {
        double p = options[i]->Price();
        if (p <= 0.0) {
            std::cerr << "[FAIL] Non-positive polymorphic price for " << *options[i] << std::endl;
            allPassed = false;
        }
        else {
            std::cout << "[PASS] Polymorphic Option[" << i << "]: " << *options[i]
                      << " -> Price=" << p << std::endl;
        }
    }

    if (allPassed) {
        std::cout << "All PerpetualAmericanOption and AmericanOption tests passed." << std::endl;
        return 0;
    }
    return 1;
}
