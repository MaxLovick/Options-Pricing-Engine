/* Option.h */

#ifndef OPTION_H
#define OPTION_H

#include <iostream>
#include <memory>
#include <string>

namespace Max {
    namespace Options {

        // identifies which option parameter to read or modify
        enum class OptionParameter {
            Spot,
            Strike,
            Expiry,
            Rate,
            Volatility,
            Carry
        };

        // identifies which pricing quantity or sensitivity to evaluate
        enum class OptionMetric {
            Price,
            Delta,
            Gamma,
            Vega,
            Theta,
            ApproxDelta,
            ApproxGamma
        };

        class Option {
        private:
            double m_S;
            double m_K;
            double m_r;
            double m_sig;
            double m_b;
            std::string m_optType;

            // normalizes and validates the option type string
            std::string NormalizeOptionType(const std::string& optType) const;

        public:
            // constructors and destructor
            Option();
            Option(double S, double K, double r, double sig, double b, const std::string& optType = "C");
            Option(const Option& source);
            virtual ~Option();

            // assignment operator
            Option& operator = (const Option& source);

            // get functions for the option parameters
            double Spot() const;
            double Strike() const;
            double Rate() const;
            double Volatility() const;
            double Carry() const;
            std::string OptionType() const;

            // set functions for the option parameters
            void Spot(double S);
            void Strike(double K);
            void Rate(double r);
            void Volatility(double sig);
            void Carry(double b);
            void OptionType(const std::string& optType);

            // switch between call and put option type
            void Toggle();

            // generic parameter getter and setter for matrix pricing
            virtual double GetParameter(OptionParameter param) const;
            virtual void SetParameter(OptionParameter param, double value);

            // exact option price using stored or explicit spot price
            virtual double Price() const;
            virtual double Price(double S) const = 0;

            // option sensitivities (base class defaults to divided differences when no exact formula exists)
            virtual double Delta() const;
            virtual double Delta(double S) const;
            virtual double Gamma() const;
            virtual double Gamma(double S) const;
            virtual double Vega() const;
            virtual double Vega(double S) const;
            virtual double Theta() const;
            virtual double Theta(double S) const;

            // numerical sensitivities using 3-point central divided differences
            double ApproxDelta(double h) const;
            double ApproxDelta(double S, double h) const;
            double ApproxGamma(double h) const;
            double ApproxGamma(double S, double h) const;

            // evaluates any requested option metric
            double Evaluate(OptionMetric metric, double h = 1e-4) const;

            // polymorphic copy for matrix pricing without mutating the source option
            virtual std::unique_ptr<Option> Clone() const = 0;

            // returns a description of the option
            virtual std::string ToString() const;
        };

        // send the option description to the ostream
        std::ostream& operator << (std::ostream& os, const Option& option);

    }
}

#endif
