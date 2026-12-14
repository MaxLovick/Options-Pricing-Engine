/* EuropeanOption.h */

#ifndef EUROPEANOPTION_H
#define EUROPEANOPTION_H

#include <memory>
#include <string>
#include "Option.h"

namespace Max {
    namespace Options {

        class EuropeanOption : public Option {
        private:
            double m_T;

            // standard normal density and cumulative distribution using Boost Math
            double NormalPdf(double x) const;
            double NormalCdf(double x) const;

            // internal helper functions for d1, d2, and kernel pricing/greek calculations
            double ComputeD1(double S) const;
            double CallPrice(double S) const;
            double PutPrice(double S) const;
            double CallDelta(double S) const;
            double PutDelta(double S) const;
            double CallTheta(double S) const;
            double PutTheta(double S) const;

        public:
            // constructors and destructor
            EuropeanOption();
            EuropeanOption(double S, double K, double T, double r, double sig, double b, const std::string& optType = "C");
            EuropeanOption(double S, double K, double T, double r, double sig, const std::string& optType = "C");
            EuropeanOption(const EuropeanOption& source);
            ~EuropeanOption();

            // assignment operator
            EuropeanOption& operator = (const EuropeanOption& source);

            // get and set functions for expiry time
            double Expiry() const;
            void Expiry(double T);

            // generic parameter getter and setter supporting expiry T
            double GetParameter(OptionParameter param) const;
            void SetParameter(OptionParameter param, double value);

            // bring base no-argument overloads into scope
            using Option::Price;
            using Option::Delta;
            using Option::Gamma;
            using Option::Vega;
            using Option::Theta;

            // exact Black-Scholes price and sensitivities
            double Price(double S) const;
            double Delta(double S) const;
            double Gamma(double S) const;
            double Vega(double S) const;
            double Theta(double S) const;

            // put-call parity approach 1: compute the corresponding opposite option price
            double ParityPrice() const;
            double ParityPrice(double S) const;
            double ParityPriceFromValue(double knownPrice) const;
            double ParityPriceFromValue(double S, double knownPrice) const;

            // put-call parity approach 2: check if given call and put prices satisfy parity
            bool SatisfiesParity(double callPrice, double putPrice, double tolerance = 1e-4) const;
            bool SatisfiesParity(double S, double callPrice, double putPrice, double tolerance = 1e-4) const;

            // polymorphic copy
            std::unique_ptr<Option> Clone() const;

            // return description of the European option
            std::string ToString() const;
        };

    }
}

#endif
