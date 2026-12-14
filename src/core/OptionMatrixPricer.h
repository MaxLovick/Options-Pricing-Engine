/* OptionMatrixPricer.h */

#ifndef OPTIONMATRIXPRICER_H
#define OPTIONMATRIXPRICER_H

#include <memory>
#include <vector>
#include "Option.h"
#include "ParameterMatrix.h"
#include "ParameterMatrixGenerator.h"

namespace Max {
    namespace Options {

        class OptionMatrixPricer {
        private:
            double m_h;

        public:
            // constructors and destructor
            OptionMatrixPricer();
            OptionMatrixPricer(double h);
            OptionMatrixPricer(const OptionMatrixPricer& source);
            ~OptionMatrixPricer();

            // assignment operator
            OptionMatrixPricer& operator = (const OptionMatrixPricer& source);

            // get and set default step size for divided-difference metrics
            double StepSize() const;
            void StepSize(double h);

            // generic pricing method invoking virtual Price() for each row in a ParameterMatrix
            std::vector<double> Price(const Option& option,
                                      const ParameterMatrix& matrix) const;

            // generic pricing method using any ParameterMatrixGenerator interface
            std::vector<double> Price(const Option& option,
                                      const ParameterMatrixGenerator& generator) const;

            // generic metric evaluation for each row in a ParameterMatrix
            std::vector<double> Evaluate(const Option& option,
                                         const ParameterMatrix& matrix,
                                         OptionMetric metric) const;

            // generic metric evaluation using any ParameterMatrixGenerator interface
            std::vector<double> Evaluate(const Option& option,
                                         const ParameterMatrixGenerator& generator,
                                         OptionMetric metric) const;

            // evaluate both Call and Put metrics for each row in a ParameterMatrix
            std::vector<std::vector<double>> PriceCallPut(const Option& option,
                                                          const ParameterMatrix& matrix,
                                                          OptionMetric metric = OptionMetric::Price) const;

            // price a heterogeneous vector of polymorphic Option objects
            std::vector<double> PricePortfolio(const std::vector<std::unique_ptr<Option>>& options) const;
        };

    }
}

#endif
