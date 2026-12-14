/* ParameterMatrix.h */

#ifndef PARAMETERMATRIX_H
#define PARAMETERMATRIX_H

#include <cstddef>
#include <iostream>
#include <string>
#include <vector>
#include "Option.h"

namespace Max {
    namespace Options {

        // convert between OptionParameter enum and readable column names
        std::string ParameterToString(OptionParameter param);
        OptionParameter StringToParameter(const std::string& name);

        class ParameterMatrix {
        private:
            std::vector<OptionParameter> m_columns;
            std::vector<std::vector<double>> m_data;

        public:
            // constructors and destructor
            ParameterMatrix();
            ParameterMatrix(const std::vector<OptionParameter>& columns);
            ParameterMatrix(const std::vector<OptionParameter>& columns,
                            const std::vector<std::vector<double>>& rows);
            ParameterMatrix(const ParameterMatrix& source);
            ~ParameterMatrix();

            // assignment operator
            ParameterMatrix& operator = (const ParameterMatrix& source);

            // add a parameter row matching the column specification
            void AddRow(const std::vector<double>& row);

            // remove all rows while preserving column layout
            void Clear();

            // matrix dimensions and status
            std::size_t RowCount() const;
            std::size_t ColCount() const;
            bool Empty() const;

            // access column definitions, rows, and raw data
            const std::vector<OptionParameter>& Columns() const;
            const std::vector<double>& Row(std::size_t rowIndex) const;
            const std::vector<std::vector<double>>& Data() const;

            // bounds-checked element access
            double At(std::size_t rowIndex, std::size_t colIndex) const;
            double& At(std::size_t rowIndex, std::size_t colIndex);
            double operator () (std::size_t rowIndex, std::size_t colIndex) const;
            double& operator () (std::size_t rowIndex, std::size_t colIndex);

            // return a formatted text representation of the parameter matrix
            std::string ToString() const;
        };

        // send the parameter matrix description to the ostream
        std::ostream& operator << (std::ostream& os, const ParameterMatrix& matrix);

    }
}

#endif
