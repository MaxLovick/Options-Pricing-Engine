/* AmericanOption.cpp */

#include <algorithm>
#include <cmath>
#include <sstream>
#include <vector>
#include "AmericanOption.h"
#include "OptionException.h"

namespace Max {
    namespace Options {

        // Cox-Ross-Rubinstein binomial tree pricer supporting generalized cost of carry b
        double AmericanOption::BinomialTreePrice(double S) const {
            if (S <= 0.0) {
                throw InvalidParameterException("spot price S must be positive");
            }

            double K = Strike();
            double r = Rate();
            double sig = Volatility();
            double b = Carry();
            bool isCall = (OptionType() == "C");

            double dt = m_T / static_cast<double>(m_steps);
            double u = std::exp(sig * std::sqrt(dt));
            double d = 1.0 / u;
            double growth = std::exp(b * dt);
            double p = (growth - d) / (u - d);

            if (p <= 0.0 || p >= 1.0) {
                throw InvalidParameterException("binomial tree risk-neutral probability out of bounds; increase step count");
            }

            double discount = std::exp(-r * dt);

            // terminal option values at expiry (step N)
            std::vector<double> values(m_steps + 1);
            for (std::size_t i = 0; i <= m_steps; i++) {
                double spotNode = S * std::pow(u, static_cast<double>(i))
                                    * std::pow(d, static_cast<double>(m_steps - i));
                if (isCall) {
                    values[i] = std::max(spotNode - K, 0.0);
                }
                else {
                    values[i] = std::max(K - spotNode, 0.0);
                }
            }

            // backward induction with early exercise check at every node
            for (std::size_t step = m_steps; step > 0; step--) {
                std::size_t level = step - 1;
                for (std::size_t i = 0; i <= level; i++) {
                    double holdValue = discount * (p * values[i + 1] + (1.0 - p) * values[i]);
                    double spotNode = S * std::pow(u, static_cast<double>(i))
                                        * std::pow(d, static_cast<double>(level - i));
                    double exerciseValue = isCall ? std::max(spotNode - K, 0.0)
                                                  : std::max(K - spotNode, 0.0);
                    values[i] = std::max(holdValue, exerciseValue);
                }
            }

            return values[0];
        }

        // default constructor creates a 1-year American call stock option
        AmericanOption::AmericanOption() : Option(), m_T(1.0), m_steps(200) {
        }

        // general constructor with explicit cost of carry b
        AmericanOption::AmericanOption(double S, double K, double T, double r, double sig, double b,
                                       const std::string& optType, std::size_t steps)
            : Option(S, K, r, sig, b, optType), m_T(T), m_steps(steps) {
            if (m_T <= 0.0) {
                throw InvalidParameterException("expiry time T must be positive");
            }
            if (m_steps == 0) {
                throw InvalidParameterException("binomial tree steps must be positive");
            }
        }

        // stock option constructor where cost of carry b equals interest rate r
        AmericanOption::AmericanOption(double S, double K, double T, double r, double sig,
                                       const std::string& optType, std::size_t steps)
            : Option(S, K, r, sig, r, optType), m_T(T), m_steps(steps) {
            if (m_T <= 0.0) {
                throw InvalidParameterException("expiry time T must be positive");
            }
            if (m_steps == 0) {
                throw InvalidParameterException("binomial tree steps must be positive");
            }
        }

        // copy constructor
        AmericanOption::AmericanOption(const AmericanOption& source)
            : Option(source), m_T(source.m_T), m_steps(source.m_steps) {
        }

        // destructor
        AmericanOption::~AmericanOption() {
        }

        // assignment operator
        AmericanOption& AmericanOption::operator = (const AmericanOption& source) {
            if (this != &source) {
                Option::operator = (source);
                m_T = source.m_T;
                m_steps = source.m_steps;
            }

            return *this;
        }

        // return expiry time
        double AmericanOption::Expiry() const {
            return m_T;
        }

        // set expiry time
        void AmericanOption::Expiry(double T) {
            if (T <= 0.0) {
                throw InvalidParameterException("expiry time T must be positive");
            }
            m_T = T;
        }

        // return binomial tree step count
        std::size_t AmericanOption::Steps() const {
            return m_steps;
        }

        // set binomial tree step count
        void AmericanOption::Steps(std::size_t steps) {
            if (steps == 0) {
                throw InvalidParameterException("binomial tree steps must be positive");
            }
            m_steps = steps;
        }

        // generic parameter getter supporting expiry T
        double AmericanOption::GetParameter(OptionParameter param) const {
            if (param == OptionParameter::Expiry) {
                return m_T;
            }

            return Option::GetParameter(param);
        }

        // generic parameter setter supporting expiry T
        void AmericanOption::SetParameter(OptionParameter param, double value) {
            if (param == OptionParameter::Expiry) {
                Expiry(value);
            }
            else {
                Option::SetParameter(param, value);
            }
        }

        // calculate American option price at spot S
        double AmericanOption::Price(double S) const {
            return BinomialTreePrice(S);
        }

        // polymorphic copy
        std::unique_ptr<Option> AmericanOption::Clone() const {
            return std::make_unique<AmericanOption>(*this);
        }

        // format the American option parameters into a string
        std::string AmericanOption::ToString() const {
            std::stringstream stream;
            stream << "AmericanOption(" << Option::ToString()
                   << ", T=" << m_T
                   << ", steps=" << m_steps << ")";
            return stream.str();
        }

    }
}
