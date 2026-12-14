/* ParameterMatrix.cpp */

#include <iomanip>
#include <sstream>
#include "ParameterMatrix.h"
#include "OptionException.h"

namespace Max {
    namespace Options {

        // convert an OptionParameter enum value to a column name
        std::string ParameterToString(OptionParameter param) {
            if (param == OptionParameter::Spot) {
                return "Spot";
            }
            else if (param == OptionParameter::Strike) {
                return "Strike";
            }
            else if (param == OptionParameter::Expiry) {
                return "Expiry";
            }
            else if (param == OptionParameter::Rate) {
                return "Rate";
            }
            else if (param == OptionParameter::Volatility) {
                return "Volatility";
            }
            else if (param == OptionParameter::Carry) {
                return "Carry";
            }
            else {
                throw InvalidParameterException("unknown option parameter");
            }
        }

        // parse a column name string into an OptionParameter enum value
        OptionParameter StringToParameter(const std::string& name) {
            if (name == "Spot" || name == "spot" || name == "S") {
                return OptionParameter::Spot;
            }
            else if (name == "Strike" || name == "strike" || name == "K") {
                return OptionParameter::Strike;
            }
            else if (name == "Expiry" || name == "expiry" || name == "T") {
                return OptionParameter::Expiry;
            }
            else if (name == "Rate" || name == "rate" || name == "r") {
                return OptionParameter::Rate;
            }
            else if (name == "Volatility" || name == "volatility" || name == "sig" || name == "sigma") {
                return OptionParameter::Volatility;
            }
            else if (name == "Carry" || name == "carry" || name == "b") {
                return OptionParameter::Carry;
            }
            else {
                throw InvalidParameterException("unknown option parameter name '" + name + "'");
            }
        }

        // default constructor creates an empty matrix
        ParameterMatrix::ParameterMatrix() : m_columns(), m_data() {
        }

        // constructor with column definitions and zero rows
        ParameterMatrix::ParameterMatrix(const std::vector<OptionParameter>& columns)
            : m_columns(columns), m_data() {
            if (m_columns.empty()) {
                throw MatrixDimensionException("parameter matrix must define at least one column");
            }
        }

        // constructor with column definitions and initial parameter rows
        ParameterMatrix::ParameterMatrix(const std::vector<OptionParameter>& columns,
                                         const std::vector<std::vector<double>>& rows)
            : m_columns(columns), m_data() {
            if (m_columns.empty()) {
                throw MatrixDimensionException("parameter matrix must define at least one column");
            }

            m_data.reserve(rows.size());
            for (std::size_t i = 0; i < rows.size(); i++) {
                AddRow(rows[i]);
            }
        }

        // copy constructor
        ParameterMatrix::ParameterMatrix(const ParameterMatrix& source)
            : m_columns(source.m_columns), m_data(source.m_data) {
        }

        // destructor
        ParameterMatrix::~ParameterMatrix() {
        }

        // assignment operator
        ParameterMatrix& ParameterMatrix::operator = (const ParameterMatrix& source) {
            if (this != &source) {
                m_columns = source.m_columns;
                m_data = source.m_data;
            }

            return *this;
        }

        // append a single row of parameter values
        void ParameterMatrix::AddRow(const std::vector<double>& row) {
            if (row.size() != m_columns.size()) {
                throw MatrixDimensionException("parameter row length does not match column count");
            }
            m_data.push_back(row);
        }

        // clear all rows
        void ParameterMatrix::Clear() {
            m_data.clear();
        }

        // return number of rows
        std::size_t ParameterMatrix::RowCount() const {
            return m_data.size();
        }

        // return number of columns
        std::size_t ParameterMatrix::ColCount() const {
            return m_columns.size();
        }

        // return true if no rows are stored
        bool ParameterMatrix::Empty() const {
            return m_data.empty();
        }

        // return column specifications
        const std::vector<OptionParameter>& ParameterMatrix::Columns() const {
            return m_columns;
        }

        // return a specific row with bounds check
        const std::vector<double>& ParameterMatrix::Row(std::size_t rowIndex) const {
            if (rowIndex >= m_data.size()) {
                throw MatrixDimensionException("row index out of range");
            }
            return m_data[rowIndex];
        }

        // return raw 2D parameter data
        const std::vector<std::vector<double>>& ParameterMatrix::Data() const {
            return m_data;
        }

        // const bounds-checked element access
        double ParameterMatrix::At(std::size_t rowIndex, std::size_t colIndex) const {
            if (rowIndex >= m_data.size() || colIndex >= m_columns.size()) {
                throw MatrixDimensionException("matrix element index out of range");
            }
            return m_data[rowIndex][colIndex];
        }

        // mutable bounds-checked element access
        double& ParameterMatrix::At(std::size_t rowIndex, std::size_t colIndex) {
            if (rowIndex >= m_data.size() || colIndex >= m_columns.size()) {
                throw MatrixDimensionException("matrix element index out of range");
            }
            return m_data[rowIndex][colIndex];
        }

        // const matrix indexing operator
        double ParameterMatrix::operator () (std::size_t rowIndex, std::size_t colIndex) const {
            return At(rowIndex, colIndex);
        }

        // mutable matrix indexing operator
        double& ParameterMatrix::operator () (std::size_t rowIndex, std::size_t colIndex) {
            return At(rowIndex, colIndex);
        }

        // format the parameter matrix into a readable table string
        std::string ParameterMatrix::ToString() const {
            std::stringstream stream;
            const int width = 12;
            stream << std::fixed << std::setprecision(4);

            for (std::size_t j = 0; j < m_columns.size(); j++) {
                stream << std::setw(width) << ParameterToString(m_columns[j]);
            }
            stream << "\n";

            for (std::size_t i = 0; i < m_data.size(); i++) {
                for (std::size_t j = 0; j < m_data[i].size(); j++) {
                    stream << std::setw(width) << m_data[i][j];
                }
                stream << "\n";
            }

            return stream.str();
        }

        // send the parameter matrix to the ostream
        std::ostream& operator << (std::ostream& os, const ParameterMatrix& matrix) {
            os << matrix.ToString();
            return os;
        }

    }
}
