/* test_matrix.cpp */

#include <cmath>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>
#include "../core/AmericanOption.h"
#include "../core/EuropeanOption.h"
#include "../core/Option.h"
#include "../core/OptionException.h"
#include "../core/OptionMatrixPricer.h"
#include "../core/ParameterMatrix.h"
#include "../core/ParameterMatrixGenerator.h"
#include "../core/PerpetualAmericanOption.h"

using Max::Options::AmericanOption;
using Max::Options::ConsoleMatrixGenerator;
using Max::Options::EuropeanOption;
using Max::Options::FileMatrixGenerator;
using Max::Options::HardcodedMatrixGenerator;
using Max::Options::MeshMatrixGenerator;
using Max::Options::Option;
using Max::Options::OptionException;
using Max::Options::OptionMatrixPricer;
using Max::Options::OptionMetric;
using Max::Options::OptionParameter;
using Max::Options::ParameterMatrix;
using Max::Options::ParameterMatrixGenerator;
using Max::Options::PerpetualAmericanOption;
using Max::Options::RandomMatrixGenerator;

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

    std::cout << "=== Testing ParameterMatrix, Generators, and OptionMatrixPricer ===" << std::endl;

    std::vector<OptionParameter> euroCols = {
        OptionParameter::Spot, OptionParameter::Strike, OptionParameter::Expiry,
        OptionParameter::Rate, OptionParameter::Volatility, OptionParameter::Carry
    };

    std::vector<std::vector<double>> benchmarkRows = {
        { 60.0,  65.0,  0.25, 0.08, 0.30, 0.08 },
        { 100.0, 100.0, 1.00, 0.00, 0.20, 0.00 },
        { 5.0,   10.0,  1.00, 0.12, 0.50, 0.12 },
        { 100.0, 100.0, 30.0, 0.08, 0.30, 0.08 }
    };

    double expectedCalls[4] = { 2.13337, 7.96557, 0.204058, 92.17570 };
    double expectedPuts[4]  = { 5.84628, 7.96557, 4.07326,  1.24750  };

    OptionMatrixPricer matrixPricer;
    EuropeanOption euroCallProto;
    const Option& baseOptionRef = euroCallProto;

    // 1. HardcodedMatrixGenerator -> OptionMatrixPricer::Price(const Option&, const ParameterMatrixGenerator&)
    HardcodedMatrixGenerator hardcodedGen(euroCols, benchmarkRows);
    const ParameterMatrixGenerator& genInterface = hardcodedGen;
    std::vector<double> hardcodedPrices = matrixPricer.Price(baseOptionRef, genInterface);
    for (std::size_t i = 0; i < 4; i++) {
        allPassed &= CheckNear("HardcodedGenerator Row " + std::to_string(i + 1),
                               hardcodedPrices[i], expectedCalls[i], 1e-4);
    }

    // verify Evaluate (Delta) and PriceCallPut via ParameterMatrix
    ParameterMatrix hardMatrix = genInterface.Generate();
    std::vector<double> callDeltas = matrixPricer.Evaluate(baseOptionRef, hardMatrix, OptionMetric::Delta);
    allPassed &= CheckNear("Evaluate Delta Row 1", callDeltas[0], EuropeanOption(60.0, 65.0, 0.25, 0.08, 0.30, "C").Delta(), 1e-9);
    std::vector<std::vector<double>> callPutPrices = matrixPricer.PriceCallPut(baseOptionRef, hardMatrix);
    for (std::size_t i = 0; i < 4; i++) {
        allPassed &= CheckNear("PriceCallPut Put Row " + std::to_string(i + 1),
                               callPutPrices[i][1], expectedPuts[i], 1e-4);
    }

    // 2. MeshMatrixGenerator (spot sweep S = 50, 60, 70, 80)
    std::vector<double> baseRow = { 60.0, 65.0, 0.25, 0.08, 0.30, 0.08 };
    MeshMatrixGenerator meshGen(euroCols, baseRow, OptionParameter::Spot, 50.0, 80.0, 10.0);
    std::vector<double> meshPrices = matrixPricer.Price(baseOptionRef, meshGen);
    if (meshPrices.size() != 4) {
        std::cerr << "[FAIL] MeshMatrixGenerator expected 4 rows, got " << meshPrices.size() << std::endl;
        allPassed = false;
    }
    else {
        allPassed &= CheckNear("MeshMatrixGenerator at S=60", meshPrices[1], expectedCalls[0], 1e-4);
    }

    // 3. FileMatrixGenerator (write temporary CSV, parse with header, price, and remove)
    const std::string tempPath = "temp_test_params.csv";
    {
        std::ofstream out(tempPath);
        out << "Spot,Strike,Expiry,Rate,Volatility,Carry\n";
        out << "60.0,65.0,0.25,0.08,0.30,0.08\n";
        out << "100.0,100.0,1.0,0.0,0.20,0.0\n";
    }
    FileMatrixGenerator fileGen(tempPath);
    std::vector<double> filePrices = matrixPricer.Price(baseOptionRef, fileGen);
    std::remove(tempPath.c_str());

    if (filePrices.size() != 2) {
        std::cerr << "[FAIL] FileMatrixGenerator expected 2 rows, got " << filePrices.size() << std::endl;
        allPassed = false;
    }
    else {
        allPassed &= CheckNear("FileMatrixGenerator Row 1", filePrices[0], expectedCalls[0], 1e-4);
        allPassed &= CheckNear("FileMatrixGenerator Row 2", filePrices[1], expectedCalls[1], 1e-4);
    }

    // 4. RandomMatrixGenerator (bounded random parameter sets)
    std::vector<double> mins = { 80.0,  90.0,  0.25, 0.01, 0.15, 0.01 };
    std::vector<double> maxs = { 120.0, 110.0, 2.00, 0.08, 0.45, 0.08 };
    RandomMatrixGenerator randomGen(euroCols, mins, maxs, 10, 99);
    ParameterMatrix randMatrix = randomGen.Generate();
    std::vector<double> randPrices = matrixPricer.Price(baseOptionRef, randMatrix);

    if (randPrices.size() != 10) {
        std::cerr << "[FAIL] RandomMatrixGenerator expected 10 rows" << std::endl;
        allPassed = false;
    }
    for (std::size_t i = 0; i < randMatrix.RowCount(); i++) {
        for (std::size_t j = 0; j < randMatrix.ColCount(); j++) {
            double val = randMatrix(i, j);
            if (val < mins[j] || val > maxs[j]) {
                std::cerr << "[FAIL] RandomMatrixGenerator value out of bounds" << std::endl;
                allPassed = false;
            }
        }
        if (randPrices[i] < 0.0) {
            std::cerr << "[FAIL] Random option price was negative" << std::endl;
            allPassed = false;
        }
    }
    std::cout << "[PASS] RandomMatrixGenerator generated and priced " << randPrices.size() << " options." << std::endl;

    // 5. ConsoleMatrixGenerator (tested via std::istringstream)
    std::istringstream mockConsole("2\n60 65 0.25 0.08 0.30 0.08\n100 100 1.0 0.0 0.20 0.0\n");
    ConsoleMatrixGenerator consoleGen(euroCols, mockConsole, nullptr);
    std::vector<double> consolePrices = matrixPricer.Price(baseOptionRef, consoleGen);
    if (consolePrices.size() != 2) {
        std::cerr << "[FAIL] ConsoleMatrixGenerator expected 2 rows" << std::endl;
        allPassed = false;
    }
    else {
        allPassed &= CheckNear("ConsoleMatrixGenerator Row 1", consolePrices[0], expectedCalls[0], 1e-4);
        allPassed &= CheckNear("ConsoleMatrixGenerator Row 2", consolePrices[1], expectedCalls[1], 1e-4);
    }

    // 6. Polymorphic pricing across PerpetualAmericanOption and AmericanOption via Option&
    std::vector<OptionParameter> perpCols = {
        OptionParameter::Spot, OptionParameter::Strike,
        OptionParameter::Rate, OptionParameter::Volatility, OptionParameter::Carry
    };
    HardcodedMatrixGenerator perpGen(perpCols, {
        { 110.0, 100.0, 0.10, 0.10, 0.02 }
    });
    PerpetualAmericanOption perpProto;
    std::vector<double> perpPrices = matrixPricer.Price(perpProto, perpGen);
    allPassed &= CheckNear("OptionMatrixPricer on PerpetualAmericanOption", perpPrices[0], 18.50350, 1e-4);

    AmericanOption amerProto(100.0, 100.0, 1.0, 0.05, 0.20, "P", 200);
    std::vector<double> amerPrices = matrixPricer.Price(amerProto, hardcodedGen);
    if (amerPrices.size() != 4 || amerPrices[0] <= expectedPuts[0]) {
        std::cerr << "[FAIL] OptionMatrixPricer on AmericanOption Put failed early exercise check" << std::endl;
        allPassed = false;
    }
    else {
        std::cout << "[PASS] OptionMatrixPricer priced 4 AmericanOption puts (Row 1=" << amerPrices[0] << ")." << std::endl;
    }

    // 7. PricePortfolio on a heterogeneous vector of Option subclasses
    std::vector<std::unique_ptr<Option>> portfolio;
    portfolio.push_back(std::make_unique<EuropeanOption>(60.0, 65.0, 0.25, 0.08, 0.30, "C"));
    portfolio.push_back(std::make_unique<AmericanOption>(60.0, 65.0, 0.25, 0.08, 0.30, "P", 200));
    portfolio.push_back(std::make_unique<PerpetualAmericanOption>(110.0, 100.0, 0.10, 0.10, 0.02, "C"));

    std::vector<double> portfolioPrices = matrixPricer.PricePortfolio(portfolio);
    allPassed &= CheckNear("PricePortfolio[0] European Call", portfolioPrices[0], expectedCalls[0], 1e-4);
    allPassed &= CheckNear("PricePortfolio[2] Perpetual Call", portfolioPrices[2], 18.50350, 1e-4);

    // 8. MatrixDimensionException check
    bool caughtDim = false;
    try {
        ParameterMatrix badMat(euroCols);
        badMat.AddRow({ 100.0, 100.0 });
    }
    catch (const OptionException&) {
        caughtDim = true;
    }
    if (!caughtDim) {
        std::cerr << "[FAIL] Expected MatrixDimensionException for mismatched row length" << std::endl;
        allPassed = false;
    }

    if (allPassed) {
        std::cout << "All Matrix, Generator, and OptionMatrixPricer tests passed." << std::endl;
        return 0;
    }
    return 1;
}
