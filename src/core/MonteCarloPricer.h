/* MonteCarloPricer.h */

#ifndef MONTECARLOPRICER_H
#define MONTECARLOPRICER_H

#include <cstddef>
#include <string>
#include <vector>
#include "EuropeanOption.h"
#include "ParameterMatrix.h"

namespace Max {
    namespace Options {

        // holds the output summary of a single Monte Carlo simulation run
        struct MCResult {
            double price;
            double sd;
            double se;
            std::size_t originHits;
        };

        class MonteCarloPricer {
        private:
            std::size_t m_timeSteps;
            std::size_t m_simulations;
            unsigned int m_seed;

            // terminal payoff function for a European call or put
            double Payoff(double spotAtExpiry, double strike, const std::string& optType) const;

        public:
            // constructors and destructor
            MonteCarloPricer();
            MonteCarloPricer(std::size_t timeSteps, std::size_t simulations, unsigned int seed = 42);
            MonteCarloPricer(const MonteCarloPricer& source);
            ~MonteCarloPricer();

            // assignment operator
            MonteCarloPricer& operator = (const MonteCarloPricer& source);

            // get and set functions for simulation configuration
            std::size_t TimeSteps() const;
            void TimeSteps(std::size_t timeSteps);
            std::size_t Simulations() const;
            void Simulations(std::size_t simulations);
            unsigned int Seed() const;
            void Seed(unsigned int seed);

            // run explicit Euler-Maruyama Monte Carlo simulation and return price, SD, SE, and origin hits
            MCResult Simulate(const EuropeanOption& option) const;

            // convenience method returning only the Monte Carlo estimated price
            double Price(const EuropeanOption& option) const;

            // simulate every parameter row in a ParameterMatrix
            std::vector<MCResult> SimulateMatrix(const EuropeanOption& prototype,
                                                 const ParameterMatrix& matrix) const;
        };

    }
}

#endif
