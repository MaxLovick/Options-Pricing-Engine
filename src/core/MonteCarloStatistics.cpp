/* MonteCarloStatistics.cpp */

#include <cmath>
#include "MonteCarloStatistics.h"
#include "OptionException.h"

namespace Max {
    namespace Options {

        // default constructor initializes zero rate and 1-year expiry
        MonteCarloStatistics::MonteCarloStatistics() : m_r(0.0), m_expiry(1.0) {
        }

        // parameterized constructor sets rate and expiry for discounting
        MonteCarloStatistics::MonteCarloStatistics(double r, double expiry) : m_r(r), m_expiry(expiry) {
            if (m_expiry < 0.0) {
                throw InvalidParameterException("expiry time must be non-negative");
            }
        }

        // copy constructor
        MonteCarloStatistics::MonteCarloStatistics(const MonteCarloStatistics& source)
            : m_r(source.m_r), m_expiry(source.m_expiry) {
        }

        // destructor
        MonteCarloStatistics::~MonteCarloStatistics() {
        }

        // assignment operator
        MonteCarloStatistics& MonteCarloStatistics::operator = (const MonteCarloStatistics& source) {
            if (this != &source) {
                m_r = source.m_r;
                m_expiry = source.m_expiry;
            }

            return *this;
        }

        // return risk-free rate
        double MonteCarloStatistics::Rate() const {
            return m_r;
        }

        // set risk-free rate
        void MonteCarloStatistics::Rate(double r) {
            m_r = r;
        }

        // return expiry time
        double MonteCarloStatistics::Expiry() const {
            return m_expiry;
        }

        // set expiry time
        void MonteCarloStatistics::Expiry(double expiry) {
            if (expiry < 0.0) {
                throw InvalidParameterException("expiry time must be non-negative");
            }
            m_expiry = expiry;
        }

        // compute discounted sample mean using stored rate and expiry
        double MonteCarloStatistics::Mean(const std::vector<double>& payoffs) const {
            return ComputeMean(payoffs, m_r, m_expiry);
        }

        // compute discounted sample standard deviation using stored rate and expiry
        double MonteCarloStatistics::StandardDeviation(const std::vector<double>& payoffs) const {
            return ComputeStandardDeviation(payoffs, m_r, m_expiry);
        }

        // compute discounted standard error using stored rate and expiry
        double MonteCarloStatistics::StandardError(const std::vector<double>& payoffs) const {
            return ComputeStandardError(payoffs, m_r, m_expiry);
        }

        // compute 95% confidence interval [mean - 1.96 * SE, mean + 1.96 * SE]
        std::pair<double, double> MonteCarloStatistics::ConfidenceInterval95(const std::vector<double>& payoffs) const {
            double mean = Mean(payoffs);
            double se = StandardError(payoffs);
            double margin = 1.96 * se;
            return std::make_pair(mean - margin, mean + margin);
        }

        // static helper: discounted sample mean of terminal payoffs
        double MonteCarloStatistics::ComputeMean(const std::vector<double>& payoffs, double r, double expiry) {
            if (payoffs.empty()) {
                throw InvalidParameterException("at least 1 simulation is required to compute mean");
            }
            if (expiry < 0.0) {
                throw InvalidParameterException("expiry time must be non-negative");
            }

            double sum = 0.0;
            for (std::size_t j = 0; j < payoffs.size(); j++) {
                sum += payoffs[j];
            }

            double meanPayoff = sum / static_cast<double>(payoffs.size());
            return meanPayoff * std::exp(-r * expiry);
        }

        // static helper: discounted sample standard deviation of terminal payoffs
        double MonteCarloStatistics::ComputeStandardDeviation(const std::vector<double>& payoffs, double r, double expiry) {
            std::size_t M = payoffs.size();
            if (M < 2) {
                throw InvalidParameterException("at least 2 simulations are required to compute standard deviation");
            }
            if (expiry < 0.0) {
                throw InvalidParameterException("expiry time must be non-negative");
            }

            double sum = 0.0;
            for (std::size_t j = 0; j < M; j++) {
                sum += payoffs[j];
            }
            double mean = sum / static_cast<double>(M);

            double sumSqDiff = 0.0;
            for (std::size_t j = 0; j < M; j++) {
                double diff = payoffs[j] - mean;
                sumSqDiff += diff * diff;
            }

            double variance = sumSqDiff / static_cast<double>(M - 1);
            return std::sqrt(variance) * std::exp(-r * expiry);
        }

        // static helper: discounted standard error SE = SD / sqrt(M)
        double MonteCarloStatistics::ComputeStandardError(const std::vector<double>& payoffs, double r, double expiry) {
            double sd = ComputeStandardDeviation(payoffs, r, expiry);
            return ComputeStandardError(sd, payoffs.size());
        }

        // static helper: standard error from precomputed SD and sample count
        double MonteCarloStatistics::ComputeStandardError(double sd, std::size_t sampleCount) {
            if (sampleCount == 0) {
                throw InvalidParameterException("number of simulations must be positive");
            }
            if (sd < 0.0) {
                throw InvalidParameterException("standard deviation must be non-negative");
            }

            return sd / std::sqrt(static_cast<double>(sampleCount));
        }

    }
}
