/* MonteCarloPricer.cpp */

#include <algorithm>
#include <cmath>
#include <random>
#include "MonteCarloPricer.h"
#include "MonteCarloStatistics.h"
#include "OptionException.h"

namespace Max {
    namespace Options {

        // compute terminal option payoff at expiry
        double MonteCarloPricer::Payoff(double spotAtExpiry, double strike, const std::string& optType) const {
            if (optType == "C") {
                return std::max(spotAtExpiry - strike, 0.0);
            }
            else {
                return std::max(strike - spotAtExpiry, 0.0);
            }
        }

        // default constructor uses 100 time steps, 50,000 simulations, and fixed seed 42
        MonteCarloPricer::MonteCarloPricer() : m_timeSteps(100), m_simulations(50000), m_seed(42) {
        }

        // parameterized constructor validates time steps and simulation count
        MonteCarloPricer::MonteCarloPricer(std::size_t timeSteps, std::size_t simulations, unsigned int seed)
            : m_timeSteps(timeSteps), m_simulations(simulations), m_seed(seed) {
            if (m_timeSteps == 0) {
                throw InvalidParameterException("Monte Carlo time steps must be positive");
            }
            if (m_simulations < 2) {
                throw InvalidParameterException("Monte Carlo simulation count must be at least 2");
            }
        }

        // copy constructor
        MonteCarloPricer::MonteCarloPricer(const MonteCarloPricer& source)
            : m_timeSteps(source.m_timeSteps), m_simulations(source.m_simulations), m_seed(source.m_seed) {
        }

        // destructor
        MonteCarloPricer::~MonteCarloPricer() {
        }

        // assignment operator
        MonteCarloPricer& MonteCarloPricer::operator = (const MonteCarloPricer& source) {
            if (this != &source) {
                m_timeSteps = source.m_timeSteps;
                m_simulations = source.m_simulations;
                m_seed = source.m_seed;
            }

            return *this;
        }

        // return number of Euler time steps
        std::size_t MonteCarloPricer::TimeSteps() const {
            return m_timeSteps;
        }

        // set number of Euler time steps
        void MonteCarloPricer::TimeSteps(std::size_t timeSteps) {
            if (timeSteps == 0) {
                throw InvalidParameterException("Monte Carlo time steps must be positive");
            }
            m_timeSteps = timeSteps;
        }

        // return number of Monte Carlo paths
        std::size_t MonteCarloPricer::Simulations() const {
            return m_simulations;
        }

        // set number of Monte Carlo paths
        void MonteCarloPricer::Simulations(std::size_t simulations) {
            if (simulations < 2) {
                throw InvalidParameterException("Monte Carlo simulation count must be at least 2");
            }
            m_simulations = simulations;
        }

        // return random number generator seed
        unsigned int MonteCarloPricer::Seed() const {
            return m_seed;
        }

        // set random number generator seed
        void MonteCarloPricer::Seed(unsigned int seed) {
            m_seed = seed;
        }

        // run explicit Euler-Maruyama Monte Carlo for a generalized GBM European option
        MCResult MonteCarloPricer::Simulate(const EuropeanOption& option) const {
            double S0 = option.Spot();
            double K = option.Strike();
            double T = option.Expiry();
            double r = option.Rate();
            double sig = option.Volatility();
            double b = option.Carry();
            std::string optType = option.OptionType();

            double dt = T / static_cast<double>(m_timeSteps);
            double sqrtDt = std::sqrt(dt);

            std::mt19937_64 rng(m_seed);
            std::normal_distribution<double> standardNormal(0.0, 1.0);

            std::vector<double> payoffs;
            payoffs.reserve(m_simulations);

            std::size_t originHits = 0;

            for (std::size_t sim = 0; sim < m_simulations; sim++) {
                double spot = S0;

                for (std::size_t step = 0; step < m_timeSteps; step++) {
                    double dW = standardNormal(rng);
                    spot = spot + (b * spot * dt) + (sig * spot * sqrtDt * dW);

                    if (spot <= 0.0) {
                        originHits++;
                    }
                }

                payoffs.push_back(Payoff(spot, K, optType));
            }

            MonteCarloStatistics stats(r, T);

            MCResult result;
            result.price = stats.Mean(payoffs);
            result.sd = stats.StandardDeviation(payoffs);
            result.se = stats.StandardError(payoffs);
            result.originHits = originHits;
            return result;
        }

        // return discounted Monte Carlo option price
        double MonteCarloPricer::Price(const EuropeanOption& option) const {
            return Simulate(option).price;
        }

        // simulate each parameter row in a ParameterMatrix using a EuropeanOption prototype
        std::vector<MCResult> MonteCarloPricer::SimulateMatrix(const EuropeanOption& prototype,
                                                               const ParameterMatrix& matrix) const {
            const std::vector<OptionParameter>& columns = matrix.Columns();
            std::vector<MCResult> results;
            results.reserve(matrix.RowCount());

            for (std::size_t i = 0; i < matrix.RowCount(); i++) {
                EuropeanOption opt(prototype);
                const std::vector<double>& row = matrix.Row(i);

                for (std::size_t j = 0; j < columns.size(); j++) {
                    opt.SetParameter(columns[j], row[j]);
                }

                results.push_back(Simulate(opt));
            }

            return results;
        }

    }
}
