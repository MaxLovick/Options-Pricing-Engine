/* MonteCarloStatistics.h */

#ifndef MONTECARLOSTATISTICS_H
#define MONTECARLOSTATISTICS_H

#include <cstddef>
#include <utility>
#include <vector>

namespace Max {
    namespace Options {

        class MonteCarloStatistics {
        private:
            double m_r;
            double m_expiry;

        public:
            // constructors and destructor
            MonteCarloStatistics();
            MonteCarloStatistics(double r, double expiry);
            MonteCarloStatistics(const MonteCarloStatistics& source);
            ~MonteCarloStatistics();

            // assignment operator
            MonteCarloStatistics& operator = (const MonteCarloStatistics& source);

            // get and set functions for risk-free rate and expiry
            double Rate() const;
            void Rate(double r);
            double Expiry() const;
            void Expiry(double expiry);

            // compute discounted sample statistics from simulated terminal payoffs
            double Mean(const std::vector<double>& payoffs) const;
            double StandardDeviation(const std::vector<double>& payoffs) const;
            double StandardError(const std::vector<double>& payoffs) const;
            std::pair<double, double> ConfidenceInterval95(const std::vector<double>& payoffs) const;

            // static utility methods matching standalone functional usage
            static double ComputeMean(const std::vector<double>& payoffs, double r, double expiry);
            static double ComputeStandardDeviation(const std::vector<double>& payoffs, double r, double expiry);
            static double ComputeStandardError(const std::vector<double>& payoffs, double r, double expiry);
            static double ComputeStandardError(double sd, std::size_t sampleCount);
        };

    }
}

#endif
