/* EuropeanOption.cpp */

#include <cmath>
#include <sstream>
#include <boost/math/distributions/normal.hpp>
#include "EuropeanOption.h"
#include "OptionException.h"

namespace Max {
    namespace Options {

        // standard normal probability density function n(x) using Boost Math
        double EuropeanOption::NormalPdf(double x) const {
            static const boost::math::normal_distribution<double> standardNormal(0.0, 1.0);
            return boost::math::pdf(standardNormal, x);
        }

        // standard normal cumulative distribution function N(x) using Boost Math
        double EuropeanOption::NormalCdf(double x) const {
            static const boost::math::normal_distribution<double> standardNormal(0.0, 1.0);
            return boost::math::cdf(standardNormal, x);
        }

        // compute d1 in the generalized Black-Scholes formula
        double EuropeanOption::ComputeD1(double S) const {
            if (S <= 0.0) {
                throw InvalidParameterException("spot price S must be positive");
            }

            double sig = Volatility();
            double K = Strike();
            double b = Carry();
            double tmp = sig * std::sqrt(m_T);

            return (std::log(S / K) + (b + 0.5 * sig * sig) * m_T) / tmp;
        }

        // exact generalized Black-Scholes call price
        double EuropeanOption::CallPrice(double S) const {
            double sig = Volatility();
            double K = Strike();
            double r = Rate();
            double b = Carry();
            double d1 = ComputeD1(S);
            double d2 = d1 - sig * std::sqrt(m_T);

            return (S * std::exp((b - r) * m_T) * NormalCdf(d1))
                 - (K * std::exp(-r * m_T) * NormalCdf(d2));
        }

        // exact generalized Black-Scholes put price
        double EuropeanOption::PutPrice(double S) const {
            double sig = Volatility();
            double K = Strike();
            double r = Rate();
            double b = Carry();
            double d1 = ComputeD1(S);
            double d2 = d1 - sig * std::sqrt(m_T);

            return (K * std::exp(-r * m_T) * NormalCdf(-d2))
                 - (S * std::exp((b - r) * m_T) * NormalCdf(-d1));
        }

        // exact call delta
        double EuropeanOption::CallDelta(double S) const {
            double r = Rate();
            double b = Carry();
            double d1 = ComputeD1(S);

            return std::exp((b - r) * m_T) * NormalCdf(d1);
        }

        // exact put delta
        double EuropeanOption::PutDelta(double S) const {
            double r = Rate();
            double b = Carry();
            double d1 = ComputeD1(S);

            return std::exp((b - r) * m_T) * (NormalCdf(d1) - 1.0);
        }

        // exact call theta
        double EuropeanOption::CallTheta(double S) const {
            double sig = Volatility();
            double K = Strike();
            double r = Rate();
            double b = Carry();
            double sqrtT = std::sqrt(m_T);
            double d1 = ComputeD1(S);
            double d2 = d1 - sig * sqrtT;

            double term1 = -(S * sig * std::exp((b - r) * m_T) * NormalPdf(d1)) / (2.0 * sqrtT);
            double term2 = -(b - r) * S * std::exp((b - r) * m_T) * NormalCdf(d1);
            double term3 = -r * K * std::exp(-r * m_T) * NormalCdf(d2);

            return term1 + term2 + term3;
        }

        // exact put theta
        double EuropeanOption::PutTheta(double S) const {
            double sig = Volatility();
            double K = Strike();
            double r = Rate();
            double b = Carry();
            double sqrtT = std::sqrt(m_T);
            double d1 = ComputeD1(S);
            double d2 = d1 - sig * sqrtT;

            double term1 = -(S * sig * std::exp((b - r) * m_T) * NormalPdf(d1)) / (2.0 * sqrtT);
            double term2 = (b - r) * S * std::exp((b - r) * m_T) * NormalCdf(-d1);
            double term3 = r * K * std::exp(-r * m_T) * NormalCdf(-d2);

            return term1 + term2 + term3;
        }

        // default constructor creates a 1-year European call stock option
        EuropeanOption::EuropeanOption() : Option(), m_T(1.0) {
        }

        // general constructor with explicit cost of carry b
        EuropeanOption::EuropeanOption(double S, double K, double T, double r, double sig, double b, const std::string& optType)
            : Option(S, K, r, sig, b, optType), m_T(T) {
            if (m_T <= 0.0) {
                throw InvalidParameterException("expiry time T must be positive");
            }
        }

        // stock option constructor where cost of carry b equals interest rate r
        EuropeanOption::EuropeanOption(double S, double K, double T, double r, double sig, const std::string& optType)
            : Option(S, K, r, sig, r, optType), m_T(T) {
            if (m_T <= 0.0) {
                throw InvalidParameterException("expiry time T must be positive");
            }
        }

        // copy constructor
        EuropeanOption::EuropeanOption(const EuropeanOption& source)
            : Option(source), m_T(source.m_T) {
        }

        // destructor
        EuropeanOption::~EuropeanOption() {
        }

        // assignment operator
        EuropeanOption& EuropeanOption::operator = (const EuropeanOption& source) {
            if (this != &source) {
                Option::operator = (source);
                m_T = source.m_T;
            }

            return *this;
        }

        // return expiry time
        double EuropeanOption::Expiry() const {
            return m_T;
        }

        // set expiry time
        void EuropeanOption::Expiry(double T) {
            if (T <= 0.0) {
                throw InvalidParameterException("expiry time T must be positive");
            }
            m_T = T;
        }

        // generic parameter getter supporting expiry T
        double EuropeanOption::GetParameter(OptionParameter param) const {
            if (param == OptionParameter::Expiry) {
                return m_T;
            }

            return Option::GetParameter(param);
        }

        // generic parameter setter supporting expiry T
        void EuropeanOption::SetParameter(OptionParameter param, double value) {
            if (param == OptionParameter::Expiry) {
                Expiry(value);
            }
            else {
                Option::SetParameter(param, value);
            }
        }

        // calculate exact European option price at spot S
        double EuropeanOption::Price(double S) const {
            if (OptionType() == "C") {
                return CallPrice(S);
            }
            else {
                return PutPrice(S);
            }
        }

        // calculate exact European option delta at spot S
        double EuropeanOption::Delta(double S) const {
            if (OptionType() == "C") {
                return CallDelta(S);
            }
            else {
                return PutDelta(S);
            }
        }

        // calculate exact European option gamma at spot S (identical for calls and puts)
        double EuropeanOption::Gamma(double S) const {
            double sig = Volatility();
            double r = Rate();
            double b = Carry();
            double d1 = ComputeD1(S);

            return (NormalPdf(d1) * std::exp((b - r) * m_T)) / (S * sig * std::sqrt(m_T));
        }

        // calculate exact European option vega at spot S (identical for calls and puts)
        double EuropeanOption::Vega(double S) const {
            double r = Rate();
            double b = Carry();
            double d1 = ComputeD1(S);

            return S * std::sqrt(m_T) * std::exp((b - r) * m_T) * NormalPdf(d1);
        }

        // calculate exact European option theta at spot S
        double EuropeanOption::Theta(double S) const {
            if (OptionType() == "C") {
                return CallTheta(S);
            }
            else {
                return PutTheta(S);
            }
        }

        // compute the opposite option price via put-call parity at the stored spot price
        double EuropeanOption::ParityPrice() const {
            return ParityPrice(Spot());
        }

        // compute the opposite option price via put-call parity at an explicit spot price
        double EuropeanOption::ParityPrice(double S) const {
            return ParityPriceFromValue(S, Price(S));
        }

        // compute the opposite option price from a given price using generalized put-call parity
        double EuropeanOption::ParityPriceFromValue(double knownPrice) const {
            return ParityPriceFromValue(Spot(), knownPrice);
        }

        // generalized put-call parity: C + K * exp(-r * T) = P + S * exp((b - r) * T)
        double EuropeanOption::ParityPriceFromValue(double S, double knownPrice) const {
            if (S <= 0.0) {
                throw InvalidParameterException("spot price S must be positive");
            }

            double K = Strike();
            double r = Rate();
            double b = Carry();
            double pvStrike = K * std::exp(-r * m_T);
            double discountedSpot = S * std::exp((b - r) * m_T);

            if (OptionType() == "C") {
                // knownPrice is C, solve for P = C + K * exp(-rT) - S * exp((b - r)T)
                return knownPrice + pvStrike - discountedSpot;
            }
            else {
                // knownPrice is P, solve for C = P + S * exp((b - r)T) - K * exp(-rT)
                return knownPrice + discountedSpot - pvStrike;
            }
        }

        // check whether a given call and put price pair satisfies parity at the stored spot price
        bool EuropeanOption::SatisfiesParity(double callPrice, double putPrice, double tolerance) const {
            return SatisfiesParity(Spot(), callPrice, putPrice, tolerance);
        }

        // check whether a given call and put price pair satisfies parity at an explicit spot price
        bool EuropeanOption::SatisfiesParity(double S, double callPrice, double putPrice, double tolerance) const {
            if (S <= 0.0) {
                throw InvalidParameterException("spot price S must be positive");
            }
            if (tolerance < 0.0) {
                throw InvalidParameterException("parity tolerance must be non-negative");
            }

            double K = Strike();
            double r = Rate();
            double b = Carry();
            double lhs = callPrice + K * std::exp(-r * m_T);
            double rhs = putPrice + S * std::exp((b - r) * m_T);

            return std::fabs(lhs - rhs) <= tolerance;
        }

        // polymorphic copy
        std::unique_ptr<Option> EuropeanOption::Clone() const {
            return std::make_unique<EuropeanOption>(*this);
        }

        // format the European option parameters into a string
        std::string EuropeanOption::ToString() const {
            std::stringstream stream;
            stream << "EuropeanOption(" << Option::ToString() << ", T=" << m_T << ")";
            return stream.str();
        }

    }
}
