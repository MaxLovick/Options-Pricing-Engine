/* Option.cpp */

#include <sstream>
#include "Option.h"
#include "OptionException.h"

namespace Max {
    namespace Options {

        // normalizes option type to uppercase "C" or "P" and validates it
        std::string Option::NormalizeOptionType(const std::string& optType) const {
            if (optType == "C" || optType == "c" || optType == "Call" || optType == "call") {
                return "C";
            }
            else if (optType == "P" || optType == "p" || optType == "Put" || optType == "put") {
                return "P";
            }
            else {
                throw InvalidOptionTypeException(optType);
            }
        }

        // default constructor initializes standard call option parameters
        Option::Option() : m_S(100.0), m_K(100.0), m_r(0.05), m_sig(0.20), m_b(0.05), m_optType("C") {
        }

        // parameterized constructor sets and validates the shared option parameters
        Option::Option(double S, double K, double r, double sig, double b, const std::string& optType)
            : m_S(S), m_K(K), m_r(r), m_sig(sig), m_b(b), m_optType(NormalizeOptionType(optType)) {
            if (m_S <= 0.0) {
                throw InvalidParameterException("spot price S must be positive");
            }
            if (m_K <= 0.0) {
                throw InvalidParameterException("strike price K must be positive");
            }
            if (m_sig <= 0.0) {
                throw InvalidParameterException("volatility sig must be positive");
            }
        }

        // copy constructor
        Option::Option(const Option& source)
            : m_S(source.m_S), m_K(source.m_K), m_r(source.m_r),
              m_sig(source.m_sig), m_b(source.m_b), m_optType(source.m_optType) {
        }

        // destructor
        Option::~Option() {
        }

        // copies the option parameters from the source option
        Option& Option::operator = (const Option& source) {
            if (this != &source) {
                m_S = source.m_S;
                m_K = source.m_K;
                m_r = source.m_r;
                m_sig = source.m_sig;
                m_b = source.m_b;
                m_optType = source.m_optType;
            }

            return *this;
        }

        // return spot price
        double Option::Spot() const {
            return m_S;
        }

        // return strike price
        double Option::Strike() const {
            return m_K;
        }

        // return risk-free interest rate
        double Option::Rate() const {
            return m_r;
        }

        // return volatility
        double Option::Volatility() const {
            return m_sig;
        }

        // return cost of carry
        double Option::Carry() const {
            return m_b;
        }

        // return option type ("C" or "P")
        std::string Option::OptionType() const {
            return m_optType;
        }

        // set spot price
        void Option::Spot(double S) {
            if (S <= 0.0) {
                throw InvalidParameterException("spot price S must be positive");
            }
            m_S = S;
        }

        // set strike price
        void Option::Strike(double K) {
            if (K <= 0.0) {
                throw InvalidParameterException("strike price K must be positive");
            }
            m_K = K;
        }

        // set risk-free interest rate
        void Option::Rate(double r) {
            m_r = r;
        }

        // set volatility
        void Option::Volatility(double sig) {
            if (sig <= 0.0) {
                throw InvalidParameterException("volatility sig must be positive");
            }
            m_sig = sig;
        }

        // set cost of carry
        void Option::Carry(double b) {
            m_b = b;
        }

        // set option type
        void Option::OptionType(const std::string& optType) {
            m_optType = NormalizeOptionType(optType);
        }

        // toggle between call and put
        void Option::Toggle() {
            if (m_optType == "C") {
                m_optType = "P";
            }
            else {
                m_optType = "C";
            }
        }

        // generic parameter getter
        double Option::GetParameter(OptionParameter param) const {
            if (param == OptionParameter::Spot) {
                return m_S;
            }
            else if (param == OptionParameter::Strike) {
                return m_K;
            }
            else if (param == OptionParameter::Rate) {
                return m_r;
            }
            else if (param == OptionParameter::Volatility) {
                return m_sig;
            }
            else if (param == OptionParameter::Carry) {
                return m_b;
            }
            else {
                throw InvalidParameterException("expiry parameter T is not supported by this option type");
            }
        }

        // generic parameter setter
        void Option::SetParameter(OptionParameter param, double value) {
            if (param == OptionParameter::Spot) {
                Spot(value);
            }
            else if (param == OptionParameter::Strike) {
                Strike(value);
            }
            else if (param == OptionParameter::Rate) {
                Rate(value);
            }
            else if (param == OptionParameter::Volatility) {
                Volatility(value);
            }
            else if (param == OptionParameter::Carry) {
                Carry(value);
            }
            else {
                throw InvalidParameterException("expiry parameter T is not supported by this option type");
            }
        }

        // calculate option price at the stored spot price
        double Option::Price() const {
            return Price(m_S);
        }

        // calculate delta at the stored spot price
        double Option::Delta() const {
            return Delta(m_S);
        }

        // default delta falls back to central divided differences
        double Option::Delta(double S) const {
            return ApproxDelta(S, 1e-4);
        }

        // calculate gamma at the stored spot price
        double Option::Gamma() const {
            return Gamma(m_S);
        }

        // default gamma falls back to central divided differences
        double Option::Gamma(double S) const {
            return ApproxGamma(S, 1e-4);
        }

        // calculate vega at the stored spot price
        double Option::Vega() const {
            return Vega(m_S);
        }

        // default vega throws if the derived option does not define it
        double Option::Vega(double S) const {
            (void)S;
            throw UnsupportedMetricException("Vega is not implemented for this option type");
        }

        // calculate theta at the stored spot price
        double Option::Theta() const {
            return Theta(m_S);
        }

        // default theta throws if the derived option does not define it
        double Option::Theta(double S) const {
            (void)S;
            throw UnsupportedMetricException("Theta is not implemented for this option type");
        }

        // approximate delta at the stored spot price using central divided differences
        double Option::ApproxDelta(double h) const {
            return ApproxDelta(m_S, h);
        }

        // approximate delta at an explicit spot price using 3-point central divided differences
        double Option::ApproxDelta(double S, double h) const {
            if (h <= 0.0) {
                throw InvalidParameterException("divided difference step size h must be positive");
            }
            if (S - h <= 0.0) {
                throw InvalidParameterException("S - h must be positive for divided differences");
            }

            return (Price(S + h) - Price(S - h)) / (2.0 * h);
        }

        // approximate gamma at the stored spot price using central divided differences
        double Option::ApproxGamma(double h) const {
            return ApproxGamma(m_S, h);
        }

        // approximate gamma at an explicit spot price using 3-point central divided differences
        double Option::ApproxGamma(double S, double h) const {
            if (h <= 0.0) {
                throw InvalidParameterException("divided difference step size h must be positive");
            }
            if (S - h <= 0.0) {
                throw InvalidParameterException("S - h must be positive for divided differences");
            }

            return (Price(S + h) - 2.0 * Price(S) + Price(S - h)) / (h * h);
        }

        // evaluate any requested metric on this option
        double Option::Evaluate(OptionMetric metric, double h) const {
            if (metric == OptionMetric::Price) {
                return Price();
            }
            else if (metric == OptionMetric::Delta) {
                return Delta();
            }
            else if (metric == OptionMetric::Gamma) {
                return Gamma();
            }
            else if (metric == OptionMetric::Vega) {
                return Vega();
            }
            else if (metric == OptionMetric::Theta) {
                return Theta();
            }
            else if (metric == OptionMetric::ApproxDelta) {
                return ApproxDelta(h);
            }
            else if (metric == OptionMetric::ApproxGamma) {
                return ApproxGamma(h);
            }
            else {
                throw UnsupportedMetricException("unknown option metric");
            }
        }

        // format the shared option parameters into a string
        std::string Option::ToString() const {
            std::stringstream stream;
            stream << "Type=" << m_optType
                   << ", S=" << m_S
                   << ", K=" << m_K
                   << ", r=" << m_r
                   << ", sig=" << m_sig
                   << ", b=" << m_b;
            return stream.str();
        }

        // send the option description to the ostream
        std::ostream& operator << (std::ostream& os, const Option& option) {
            os << option.ToString();
            return os;
        }

    }
}
