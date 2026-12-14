/* AmericanOption.h */

#ifndef AMERICANOPTION_H
#define AMERICANOPTION_H

#include <cstddef>
#include <memory>
#include <string>
#include "Option.h"

namespace Max {
    namespace Options {

        class AmericanOption : public Option {
        private:
            double m_T;
            std::size_t m_steps;

            // Cox-Ross-Rubinstein binomial tree pricer with early exercise at each node
            double BinomialTreePrice(double S) const;

        public:
            // constructors and destructor
            AmericanOption();
            AmericanOption(double S, double K, double T, double r, double sig, double b,
                           const std::string& optType = "C", std::size_t steps = 200);
            AmericanOption(double S, double K, double T, double r, double sig,
                           const std::string& optType = "C", std::size_t steps = 200);
            AmericanOption(const AmericanOption& source);
            ~AmericanOption();

            // assignment operator
            AmericanOption& operator = (const AmericanOption& source);

            // get and set functions for expiry time
            double Expiry() const;
            void Expiry(double T);

            // get and set functions for binomial tree step count
            std::size_t Steps() const;
            void Steps(std::size_t steps);

            // generic parameter getter and setter supporting expiry T
            double GetParameter(OptionParameter param) const;
            void SetParameter(OptionParameter param, double value);

            // bring base no-argument Price() overload into scope
            using Option::Price;

            // American option price at spot S using CRR binomial tree
            double Price(double S) const;

            // polymorphic copy
            std::unique_ptr<Option> Clone() const;

            // return description of the American option
            std::string ToString() const;
        };

    }
}

#endif
