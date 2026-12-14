/* PerpetualAmericanOption.cpp */

#include <cmath>
#include <sstream>
#include "PerpetualAmericanOption.h"
#include "OptionException.h"

namespace Max {
    namespace Options {

        // exact perpetual American call option price
        double PerpetualAmericanOption::CallPrice(double S) const {
            if (S <= 0.0) {
                throw InvalidParameterException("spot price S must be positive");
            }

            double K = Strike();
            double r = Rate();
            double sig = Volatility();
            double b = Carry();

            double sig2 = sig * sig;
            double fac = (b / sig2) - 0.5;
            double discriminant = fac * fac + (2.0 * r / sig2);

            if (discriminant < 0.0) {
                throw InvalidParameterException("negative discriminant in perpetual American call formula");
            }

            double y1 = 0.5 - (b / sig2) + std::sqrt(discriminant);

            if (y1 == 1.0) {
                return S;
            }

            double base = ((y1 - 1.0) / y1) * (S / K);
            return (K / (y1 - 1.0)) * std::pow(base, y1);
        }

        // exact perpetual American put option price
        double PerpetualAmericanOption::PutPrice(double S) const {
            if (S <= 0.0) {
                throw InvalidParameterException("spot price S must be positive");
            }

            double K = Strike();
            double r = Rate();
            double sig = Volatility();
            double b = Carry();

            double sig2 = sig * sig;
            double fac = (b / sig2) - 0.5;
            double discriminant = fac * fac + (2.0 * r / sig2);

            if (discriminant < 0.0) {
                throw InvalidParameterException("negative discriminant in perpetual American put formula");
            }

            double y2 = 0.5 - (b / sig2) - std::sqrt(discriminant);

            if (y2 == 0.0) {
                return S;
            }

            double base = ((y2 - 1.0) / y2) * (S / K);
            return (K / (1.0 - y2)) * std::pow(base, y2);
        }

        // default constructor initializes a perpetual American call option
        PerpetualAmericanOption::PerpetualAmericanOption() : Option(110.0, 100.0, 0.1, 0.1, 0.02, "C") {
        }

        // parameterized constructor
        PerpetualAmericanOption::PerpetualAmericanOption(double S, double K, double r, double sig, double b, const std::string& optType)
            : Option(S, K, r, sig, b, optType) {
        }

        // copy constructor
        PerpetualAmericanOption::PerpetualAmericanOption(const PerpetualAmericanOption& source)
            : Option(source) {
        }

        // destructor
        PerpetualAmericanOption::~PerpetualAmericanOption() {
        }

        // assignment operator
        PerpetualAmericanOption& PerpetualAmericanOption::operator = (const PerpetualAmericanOption& source) {
            if (this != &source) {
                Option::operator = (source);
            }

            return *this;
        }

        // calculate exact perpetual American option price at spot S
        double PerpetualAmericanOption::Price(double S) const {
            if (OptionType() == "C") {
                return CallPrice(S);
            }
            else {
                return PutPrice(S);
            }
        }

        // polymorphic copy
        std::unique_ptr<Option> PerpetualAmericanOption::Clone() const {
            return std::make_unique<PerpetualAmericanOption>(*this);
        }

        // format the perpetual American option parameters into a string
        std::string PerpetualAmericanOption::ToString() const {
            std::stringstream stream;
            stream << "PerpetualAmericanOption(" << Option::ToString() << ")";
            return stream.str();
        }

    }
}
