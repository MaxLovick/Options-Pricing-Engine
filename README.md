# C++23 Options Pricing Engine

A C++23 library for pricing stock, dividend, futures, and currency options. It covers exact closed-form pricing, binomial tree pricing for early-exercise options, Monte Carlo simulation, and batch pricing across tables of option parameters.

---

## Features

### 1. Option Types
All option contracts inherit from a single `Option` base class that holds the shared parameters (spot price, strike price, interest rate, volatility, cost of carry, and Call/Put type) and provides numerical Delta and Gamma using central divided differences.

- **European Options (`EuropeanOption`)**: Prices European calls and puts using the generalized Black-Scholes formula, computes exact Greeks (`Delta`, `Gamma`, `Vega`, `Theta`), and checks or derives opposite prices using Put-Call Parity.
- **American Options (`AmericanOption`)**: Prices finite-expiry American calls and puts using a Cox-Ross-Rubinstein (CRR) binomial tree, checking whether early exercise is better than holding at every step.
- **Perpetual American Options (`PerpetualAmericanOption`)**: Prices perpetual American calls and puts (options with no expiration date) using their exact closed-form formulas.

### 2. Monte Carlo Pricing
- **Simulator (`MonteCarloPricer`)**: Estimates European option prices by simulating thousands of random asset price paths using the  Euler-Maruyama method.
- **Statistics (`MonteCarloStatistics`)**: Calculates the discounted average price, standard deviation, standard error, and 95% confidence interval from simulated payoffs so you can measure how accurate a run is.

### 3. Batch & Matrix Pricing
Instead of pricing one option at a time, you can pass a whole table of option parameters into the pricer:

- **Parameter Table (`ParameterMatrix`)**: Stores rows of option parameters along with which parameter each column represents.
- **Data Sources (`ParameterMatrixGenerator`)**: A common interface for building parameter tables from different sources:
  - `HardcodedMatrixGenerator` — fixed values defined in code
  - `MeshMatrixGenerator` — sweeps one parameter across a range (for example, spot prices from 10 to 50)
  - `FileMatrixGenerator` — loads parameters from a CSV or space-separated file
  - `RandomMatrixGenerator` — generates random parameter sets inside chosen min/max bounds
  - `ConsoleMatrixGenerator` — reads parameters interactively from user input
- **Batch Pricer (`OptionMatrixPricer`)**: Takes any `Option` object (European, American, or Perpetual) and a `ParameterMatrix` or generator, calls the option's `Price()` method on every row, and returns a vector of results. It can also price a mixed list of different option types in one call (`PricePortfolio`).

---

## Folder Layout

```text
.
├── README.md
└── src/
    ├── core/
    │   ├── OptionException.h
    │   ├── Option.h / Option.cpp
    │   ├── EuropeanOption.h / EuropeanOption.cpp
    │   ├── AmericanOption.h / AmericanOption.cpp
    │   ├── PerpetualAmericanOption.h / PerpetualAmericanOption.cpp
    │   ├── MeshUtils.h / MeshUtils.cpp
    │   ├── ParameterMatrix.h / ParameterMatrix.cpp
    │   ├── ParameterMatrixGenerator.h / ParameterMatrixGenerator.cpp
    │   ├── OptionMatrixPricer.h / OptionMatrixPricer.cpp
    │   ├── MonteCarloStatistics.h / MonteCarloStatistics.cpp
    │   └── MonteCarloPricer.h / MonteCarloPricer.cpp
    └── tests/
        ├── test_european.cpp
        ├── test_perpetual.cpp
        ├── test_mc.cpp
        └── test_matrix.cpp
```

---

## How to Build and Run the Tests

### Requirements
- A C++23 compiler (`clang++`, `g++`, or MSVC)
- Boost Math headers (`<boost/math/distributions/normal.hpp>`) for the normal distribution used in `EuropeanOption`

### Commands (macOS / Linux)

```bash
# Test European pricing, Put-Call Parity, and Greeks
clang++ -std=c++23 -O2 -Wall -Wextra \
    src/core/Option.cpp src/core/EuropeanOption.cpp src/core/MeshUtils.cpp \
    src/core/ParameterMatrix.cpp src/core/ParameterMatrixGenerator.cpp src/core/OptionMatrixPricer.cpp \
    src/tests/test_european.cpp -o test_european && ./test_european

# Test Perpetual American and CRR Binomial Tree American options
clang++ -std=c++23 -O2 -Wall -Wextra \
    src/core/Option.cpp src/core/EuropeanOption.cpp src/core/AmericanOption.cpp src/core/PerpetualAmericanOption.cpp \
    src/tests/test_perpetual.cpp -o test_perpetual && ./test_perpetual

# Test Monte Carlo pricing and error statistics
clang++ -std=c++23 -O2 -Wall -Wextra \
    src/core/Option.cpp src/core/EuropeanOption.cpp src/core/ParameterMatrix.cpp \
    src/core/MonteCarloStatistics.cpp src/core/MonteCarloPricer.cpp \
    src/tests/test_mc.cpp -o test_mc && ./test_mc

# Test ParameterMatrix, all 5 generators, and OptionMatrixPricer
clang++ -std=c++23 -O2 -Wall -Wextra \
    src/core/Option.cpp src/core/EuropeanOption.cpp src/core/AmericanOption.cpp src/core/PerpetualAmericanOption.cpp \
    src/core/MeshUtils.cpp src/core/ParameterMatrix.cpp \
    src/core/ParameterMatrixGenerator.cpp src/core/OptionMatrixPricer.cpp \
    src/tests/test_matrix.cpp -o test_matrix && ./test_matrix
```

*(If Boost is installed via Homebrew on Apple Silicon, add `-I/opt/homebrew/include` to the commands above.)*

---

## Sample Benchmark Results

| Option | Parameters (S, K, T, r, sigma, b) | Call Price | Put Price |
| :--- | :--- | :---: | :---: |
| European Stock 1 | 60, 65, 0.25, 0.08, 0.30, 0.08 | `2.13337` | `5.84628` |
| European Stock 2 | 100, 100, 1.00, 0.00, 0.20, 0.00 | `7.96557` | `7.96557` |
| European Stock 3 | 5, 10, 1.00, 0.12, 0.50, 0.12 | `0.20406` | `4.07326` |
| European Stock 4 | 100, 100, 30.0, 0.08, 0.30, 0.08 | `92.17570` | `1.24750` |
| Perpetual American | 110, 100, none, 0.10, 0.10, 0.02 | `18.50350` | `3.03106` |
