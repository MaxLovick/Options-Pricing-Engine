/* PerpetualAmericanOption.h */

#ifndef PERPETUALAMERICANOPTION_H
#define PERPETUALAMERICANOPTION_H

#include <memory>
#include <string>
#include "Option.h"

namespace Max {
    namespace Options {

        class PerpetualAmericanOption : public Option {
        private:
            // kernel pricing functions for perpetual American call and put options
            double CallPrice(double S) const;
            double PutPrice(double S) const;

        public:
            // constructors and destructor
            PerpetualAmericanOption();
            PerpetualAmericanOption(double S, double K, double r, double sig, double b, const std::string& optType = "C");
            PerpetualAmericanOption(const PerpetualAmericanOption& source);
            ~PerpetualAmericanOption();

            // assignment operator
            PerpetualAmericanOption& operator = (const PerpetualAmericanOption& source);

            // bring base no-argument Price() overload into scope
            using Option::Price;

            // exact perpetual American option price at spot S
            double Price(double S) const;

            // polymorphic copy
            std::unique_ptr<Option> Clone() const;

            // return description of the perpetual American option
            std::string ToString() const;
        };

    }
}

#endif
