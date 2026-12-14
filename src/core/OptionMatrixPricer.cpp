/* OptionMatrixPricer.cpp */

#include "OptionMatrixPricer.h"
#include "OptionException.h"

namespace Max {
    namespace Options {

        // default constructor uses h = 1e-4 for divided-difference metrics
        OptionMatrixPricer::OptionMatrixPricer() : m_h(1e-4) {
        }

        // parameterized constructor sets the divided-difference step size
        OptionMatrixPricer::OptionMatrixPricer(double h) : m_h(h) {
            if (m_h <= 0.0) {
                throw InvalidParameterException("divided difference step size h must be positive");
            }
        }

        // copy constructor
        OptionMatrixPricer::OptionMatrixPricer(const OptionMatrixPricer& source) : m_h(source.m_h) {
        }

        // destructor
        OptionMatrixPricer::~OptionMatrixPricer() {
        }

        // assignment operator
        OptionMatrixPricer& OptionMatrixPricer::operator = (const OptionMatrixPricer& source) {
            if (this != &source) {
                m_h = source.m_h;
            }

            return *this;
        }

        // return divided-difference step size
        double OptionMatrixPricer::StepSize() const {
            return m_h;
        }

        // set divided-difference step size
        void OptionMatrixPricer::StepSize(double h) {
            if (h <= 0.0) {
                throw InvalidParameterException("divided difference step size h must be positive");
            }
            m_h = h;
        }

        // generic pricing method invoking virtual Price() for each row in a ParameterMatrix
        std::vector<double> OptionMatrixPricer::Price(const Option& option,
                                                      const ParameterMatrix& matrix) const {
            const std::vector<OptionParameter>& columns = matrix.Columns();
            std::vector<double> prices;
            prices.reserve(matrix.RowCount());

            for (std::size_t i = 0; i < matrix.RowCount(); i++) {
                std::unique_ptr<Option> copy = option.Clone();
                const std::vector<double>& row = matrix.Row(i);

                for (std::size_t j = 0; j < columns.size(); j++) {
                    copy->SetParameter(columns[j], row[j]);
                }

                prices.push_back(copy->Price());
            }

            return prices;
        }

        // generate a ParameterMatrix via the generator interface and price all rows
        std::vector<double> OptionMatrixPricer::Price(const Option& option,
                                                      const ParameterMatrixGenerator& generator) const {
            ParameterMatrix matrix = generator.Generate();
            return Price(option, matrix);
        }

        // generic metric evaluation for each row in a ParameterMatrix
        std::vector<double> OptionMatrixPricer::Evaluate(const Option& option,
                                                         const ParameterMatrix& matrix,
                                                         OptionMetric metric) const {
            const std::vector<OptionParameter>& columns = matrix.Columns();
            std::vector<double> results;
            results.reserve(matrix.RowCount());

            for (std::size_t i = 0; i < matrix.RowCount(); i++) {
                std::unique_ptr<Option> copy = option.Clone();
                const std::vector<double>& row = matrix.Row(i);

                for (std::size_t j = 0; j < columns.size(); j++) {
                    copy->SetParameter(columns[j], row[j]);
                }

                results.push_back(copy->Evaluate(metric, m_h));
            }

            return results;
        }

        // generate a ParameterMatrix via the generator interface and evaluate a metric on all rows
        std::vector<double> OptionMatrixPricer::Evaluate(const Option& option,
                                                         const ParameterMatrixGenerator& generator,
                                                         OptionMetric metric) const {
            ParameterMatrix matrix = generator.Generate();
            return Evaluate(option, matrix, metric);
        }

        // evaluate both Call and Put metrics for each row in a ParameterMatrix
        std::vector<std::vector<double>> OptionMatrixPricer::PriceCallPut(const Option& option,
                                                                          const ParameterMatrix& matrix,
                                                                          OptionMetric metric) const {
            const std::vector<OptionParameter>& columns = matrix.Columns();
            std::vector<std::vector<double>> results;
            results.reserve(matrix.RowCount());

            for (std::size_t i = 0; i < matrix.RowCount(); i++) {
                std::unique_ptr<Option> copy = option.Clone();
                const std::vector<double>& row = matrix.Row(i);

                for (std::size_t j = 0; j < columns.size(); j++) {
                    copy->SetParameter(columns[j], row[j]);
                }

                std::vector<double> callPut(2);
                copy->OptionType("C");
                callPut[0] = copy->Evaluate(metric, m_h);
                copy->OptionType("P");
                callPut[1] = copy->Evaluate(metric, m_h);
                results.push_back(callPut);
            }

            return results;
        }

        // price a vector of polymorphic options using their virtual Price() method
        std::vector<double> OptionMatrixPricer::PricePortfolio(const std::vector<std::unique_ptr<Option>>& options) const {
            std::vector<double> prices;
            prices.reserve(options.size());

            for (std::size_t i = 0; i < options.size(); i++) {
                if (!options[i]) {
                    throw InvalidParameterException("null option pointer in portfolio");
                }
                prices.push_back(options[i]->Price());
            }

            return prices;
        }

    }
}
