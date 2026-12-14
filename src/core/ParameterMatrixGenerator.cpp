/* ParameterMatrixGenerator.cpp */

#include <fstream>
#include <random>
#include <sstream>
#include "ParameterMatrixGenerator.h"
#include "MeshUtils.h"
#include "OptionException.h"

namespace Max {
    namespace Options {

        // helper to split a CSV or whitespace-delimited line into tokens
        static std::vector<std::string> SplitLine(const std::string& line) {
            std::vector<std::string> tokens;
            std::string cleaned = line;
            for (std::size_t i = 0; i < cleaned.size(); i++) {
                if (cleaned[i] == ',') {
                    cleaned[i] = ' ';
                }
            }

            std::stringstream stream(cleaned);
            std::string token;
            while (stream >> token) {
                tokens.push_back(token);
            }

            return tokens;
        }

        // =========================================================================
        // ParameterMatrixGenerator (Abstract Base)
        // =========================================================================

        ParameterMatrixGenerator::ParameterMatrixGenerator() {
        }

        ParameterMatrixGenerator::ParameterMatrixGenerator(const ParameterMatrixGenerator& source) {
            (void)source;
        }

        ParameterMatrixGenerator::~ParameterMatrixGenerator() {
        }

        ParameterMatrixGenerator& ParameterMatrixGenerator::operator = (const ParameterMatrixGenerator& source) {
            (void)source;
            return *this;
        }

        // =========================================================================
        // HardcodedMatrixGenerator
        // =========================================================================

        HardcodedMatrixGenerator::HardcodedMatrixGenerator(const std::vector<OptionParameter>& columns,
                                                           const std::vector<std::vector<double>>& rows)
            : ParameterMatrixGenerator(), m_columns(columns), m_rows(rows) {
            if (m_columns.empty()) {
                throw MatrixDimensionException("hardcoded generator requires at least one column");
            }
            for (std::size_t i = 0; i < m_rows.size(); i++) {
                if (m_rows[i].size() != m_columns.size()) {
                    throw MatrixDimensionException("hardcoded parameter row length does not match columns");
                }
            }
        }

        HardcodedMatrixGenerator::HardcodedMatrixGenerator(const HardcodedMatrixGenerator& source)
            : ParameterMatrixGenerator(source), m_columns(source.m_columns), m_rows(source.m_rows) {
        }

        HardcodedMatrixGenerator::~HardcodedMatrixGenerator() {
        }

        HardcodedMatrixGenerator& HardcodedMatrixGenerator::operator = (const HardcodedMatrixGenerator& source) {
            if (this != &source) {
                ParameterMatrixGenerator::operator = (source);
                m_columns = source.m_columns;
                m_rows = source.m_rows;
            }
            return *this;
        }

        ParameterMatrix HardcodedMatrixGenerator::Generate() const {
            return ParameterMatrix(m_columns, m_rows);
        }

        std::unique_ptr<ParameterMatrixGenerator> HardcodedMatrixGenerator::Clone() const {
            return std::make_unique<HardcodedMatrixGenerator>(*this);
        }

        // =========================================================================
        // MeshMatrixGenerator
        // =========================================================================

        MeshMatrixGenerator::MeshMatrixGenerator(const std::vector<OptionParameter>& columns,
                                                 const std::vector<double>& baseValues,
                                                 OptionParameter meshParam,
                                                 double start,
                                                 double end,
                                                 double step)
            : ParameterMatrixGenerator(),
              m_columns(columns),
              m_baseValues(baseValues),
              m_meshParam(meshParam),
              m_start(start),
              m_end(end),
              m_step(step) {
            if (m_columns.empty()) {
                throw MatrixDimensionException("mesh generator requires at least one column");
            }
            if (m_baseValues.size() != m_columns.size()) {
                throw MatrixDimensionException("base values length must match column count");
            }
            if (m_step <= 0.0) {
                throw InvalidParameterException("mesh step size must be positive");
            }
            if (m_end < m_start) {
                throw InvalidParameterException("mesh end must be greater than or equal to start");
            }
        }

        MeshMatrixGenerator::MeshMatrixGenerator(const MeshMatrixGenerator& source)
            : ParameterMatrixGenerator(source),
              m_columns(source.m_columns),
              m_baseValues(source.m_baseValues),
              m_meshParam(source.m_meshParam),
              m_start(source.m_start),
              m_end(source.m_end),
              m_step(source.m_step) {
        }

        MeshMatrixGenerator::~MeshMatrixGenerator() {
        }

        MeshMatrixGenerator& MeshMatrixGenerator::operator = (const MeshMatrixGenerator& source) {
            if (this != &source) {
                ParameterMatrixGenerator::operator = (source);
                m_columns = source.m_columns;
                m_baseValues = source.m_baseValues;
                m_meshParam = source.m_meshParam;
                m_start = source.m_start;
                m_end = source.m_end;
                m_step = source.m_step;
            }
            return *this;
        }

        ParameterMatrix MeshMatrixGenerator::Generate() const {
            std::vector<double> mesh = GenerateMesh(m_start, m_end, m_step);
            std::vector<OptionParameter> resultCols = m_columns;

            // locate the swept parameter column, or append it if not already present
            std::size_t meshColIndex = resultCols.size();
            for (std::size_t j = 0; j < resultCols.size(); j++) {
                if (resultCols[j] == m_meshParam) {
                    meshColIndex = j;
                    break;
                }
            }

            bool appendColumn = (meshColIndex == resultCols.size());
            if (appendColumn) {
                resultCols.push_back(m_meshParam);
            }

            ParameterMatrix matrix(resultCols);
            for (std::size_t i = 0; i < mesh.size(); i++) {
                std::vector<double> row = m_baseValues;
                if (appendColumn) {
                    row.push_back(mesh[i]);
                }
                else {
                    row[meshColIndex] = mesh[i];
                }
                matrix.AddRow(row);
            }

            return matrix;
        }

        std::unique_ptr<ParameterMatrixGenerator> MeshMatrixGenerator::Clone() const {
            return std::make_unique<MeshMatrixGenerator>(*this);
        }

        // =========================================================================
        // FileMatrixGenerator
        // =========================================================================

        FileMatrixGenerator::FileMatrixGenerator(const std::string& filePath)
            : ParameterMatrixGenerator(), m_filePath(filePath), m_columns(), m_hasHeader(true) {
            if (m_filePath.empty()) {
                throw InvalidParameterException("file path must not be empty");
            }
        }

        FileMatrixGenerator::FileMatrixGenerator(const std::string& filePath,
                                                 const std::vector<OptionParameter>& columns)
            : ParameterMatrixGenerator(), m_filePath(filePath), m_columns(columns), m_hasHeader(false) {
            if (m_filePath.empty()) {
                throw InvalidParameterException("file path must not be empty");
            }
            if (m_columns.empty()) {
                throw MatrixDimensionException("file generator requires at least one column");
            }
        }

        FileMatrixGenerator::FileMatrixGenerator(const FileMatrixGenerator& source)
            : ParameterMatrixGenerator(source),
              m_filePath(source.m_filePath),
              m_columns(source.m_columns),
              m_hasHeader(source.m_hasHeader) {
        }

        FileMatrixGenerator::~FileMatrixGenerator() {
        }

        FileMatrixGenerator& FileMatrixGenerator::operator = (const FileMatrixGenerator& source) {
            if (this != &source) {
                ParameterMatrixGenerator::operator = (source);
                m_filePath = source.m_filePath;
                m_columns = source.m_columns;
                m_hasHeader = source.m_hasHeader;
            }
            return *this;
        }

        ParameterMatrix FileMatrixGenerator::Generate() const {
            std::ifstream file(m_filePath);
            if (!file.is_open()) {
                throw InvalidParameterException("unable to open parameter file: " + m_filePath);
            }

            std::vector<OptionParameter> cols = m_columns;
            std::string line;
            bool parsedHeader = !m_hasHeader;

            while (!parsedHeader && std::getline(file, line)) {
                std::vector<std::string> tokens = SplitLine(line);
                if (tokens.empty() || tokens[0][0] == '#') {
                    continue;
                }
                cols.clear();
                for (std::size_t j = 0; j < tokens.size(); j++) {
                    cols.push_back(StringToParameter(tokens[j]));
                }
                parsedHeader = true;
            }

            if (cols.empty()) {
                throw MatrixDimensionException("parameter file does not contain column headers");
            }

            ParameterMatrix matrix(cols);
            while (std::getline(file, line)) {
                std::vector<std::string> tokens = SplitLine(line);
                if (tokens.empty() || tokens[0][0] == '#') {
                    continue;
                }
                if (tokens.size() != cols.size()) {
                    throw MatrixDimensionException("file row column count does not match header");
                }

                std::vector<double> row;
                row.reserve(tokens.size());
                for (std::size_t j = 0; j < tokens.size(); j++) {
                    std::stringstream converter(tokens[j]);
                    double value = 0.0;
                    if (!(converter >> value)) {
                        throw InvalidParameterException("failed to parse numeric value '" + tokens[j] + "'");
                    }
                    row.push_back(value);
                }
                matrix.AddRow(row);
            }

            return matrix;
        }

        std::unique_ptr<ParameterMatrixGenerator> FileMatrixGenerator::Clone() const {
            return std::make_unique<FileMatrixGenerator>(*this);
        }

        // =========================================================================
        // RandomMatrixGenerator
        // =========================================================================

        RandomMatrixGenerator::RandomMatrixGenerator(const std::vector<OptionParameter>& columns,
                                                     const std::vector<double>& minBounds,
                                                     const std::vector<double>& maxBounds,
                                                     std::size_t rowCount,
                                                     unsigned int seed)
            : ParameterMatrixGenerator(),
              m_columns(columns),
              m_minBounds(minBounds),
              m_maxBounds(maxBounds),
              m_rowCount(rowCount),
              m_seed(seed) {
            if (m_columns.empty()) {
                throw MatrixDimensionException("random generator requires at least one column");
            }
            if (m_minBounds.size() != m_columns.size() || m_maxBounds.size() != m_columns.size()) {
                throw MatrixDimensionException("min and max bounds must match column count");
            }
            for (std::size_t j = 0; j < m_columns.size(); j++) {
                if (m_minBounds[j] > m_maxBounds[j]) {
                    throw InvalidParameterException("min bound must not exceed max bound");
                }
            }
        }

        RandomMatrixGenerator::RandomMatrixGenerator(const RandomMatrixGenerator& source)
            : ParameterMatrixGenerator(source),
              m_columns(source.m_columns),
              m_minBounds(source.m_minBounds),
              m_maxBounds(source.m_maxBounds),
              m_rowCount(source.m_rowCount),
              m_seed(source.m_seed) {
        }

        RandomMatrixGenerator::~RandomMatrixGenerator() {
        }

        RandomMatrixGenerator& RandomMatrixGenerator::operator = (const RandomMatrixGenerator& source) {
            if (this != &source) {
                ParameterMatrixGenerator::operator = (source);
                m_columns = source.m_columns;
                m_minBounds = source.m_minBounds;
                m_maxBounds = source.m_maxBounds;
                m_rowCount = source.m_rowCount;
                m_seed = source.m_seed;
            }
            return *this;
        }

        ParameterMatrix RandomMatrixGenerator::Generate() const {
            std::mt19937_64 rng(m_seed);
            ParameterMatrix matrix(m_columns);

            for (std::size_t i = 0; i < m_rowCount; i++) {
                std::vector<double> row;
                row.reserve(m_columns.size());
                for (std::size_t j = 0; j < m_columns.size(); j++) {
                    std::uniform_real_distribution<double> dist(m_minBounds[j], m_maxBounds[j]);
                    row.push_back(dist(rng));
                }
                matrix.AddRow(row);
            }

            return matrix;
        }

        std::unique_ptr<ParameterMatrixGenerator> RandomMatrixGenerator::Clone() const {
            return std::make_unique<RandomMatrixGenerator>(*this);
        }

        // =========================================================================
        // ConsoleMatrixGenerator
        // =========================================================================

        ConsoleMatrixGenerator::ConsoleMatrixGenerator(const std::vector<OptionParameter>& columns,
                                                       std::istream& input,
                                                       std::ostream* output)
            : ParameterMatrixGenerator(), m_columns(columns), m_input(&input), m_output(output) {
            if (m_columns.empty()) {
                throw MatrixDimensionException("console generator requires at least one column");
            }
        }

        ConsoleMatrixGenerator::ConsoleMatrixGenerator(const ConsoleMatrixGenerator& source)
            : ParameterMatrixGenerator(source),
              m_columns(source.m_columns),
              m_input(source.m_input),
              m_output(source.m_output) {
        }

        ConsoleMatrixGenerator::~ConsoleMatrixGenerator() {
        }

        ConsoleMatrixGenerator& ConsoleMatrixGenerator::operator = (const ConsoleMatrixGenerator& source) {
            if (this != &source) {
                ParameterMatrixGenerator::operator = (source);
                m_columns = source.m_columns;
                m_input = source.m_input;
                m_output = source.m_output;
            }
            return *this;
        }

        ParameterMatrix ConsoleMatrixGenerator::Generate() const {
            if (m_output != nullptr) {
                (*m_output) << "Enter number of option rows: ";
            }

            std::size_t rowCount = 0;
            if (!((*m_input) >> rowCount)) {
                throw InvalidParameterException("failed to read row count from input stream");
            }

            ParameterMatrix matrix(m_columns);
            for (std::size_t i = 0; i < rowCount; i++) {
                if (m_output != nullptr) {
                    (*m_output) << "Row " << (i + 1) << " (";
                    for (std::size_t j = 0; j < m_columns.size(); j++) {
                        (*m_output) << ParameterToString(m_columns[j]);
                        if (j + 1 < m_columns.size()) {
                            (*m_output) << ", ";
                        }
                    }
                    (*m_output) << "): ";
                }

                std::vector<double> row;
                row.reserve(m_columns.size());
                for (std::size_t j = 0; j < m_columns.size(); j++) {
                    double value = 0.0;
                    if (!((*m_input) >> value)) {
                        throw InvalidParameterException("failed to read parameter value from input stream");
                    }
                    row.push_back(value);
                }
                matrix.AddRow(row);
            }

            return matrix;
        }

        std::unique_ptr<ParameterMatrixGenerator> ConsoleMatrixGenerator::Clone() const {
            return std::make_unique<ConsoleMatrixGenerator>(*this);
        }

    }
}
