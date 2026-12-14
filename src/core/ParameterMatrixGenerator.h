/* ParameterMatrixGenerator.h */

#ifndef PARAMETERMATRIXGENERATOR_H
#define PARAMETERMATRIXGENERATOR_H

#include <cstddef>
#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include "Option.h"
#include "ParameterMatrix.h"

namespace Max {
    namespace Options {

        // abstract interface for generating option parameter matrices from any source
        class ParameterMatrixGenerator {
        public:
            // constructors and virtual destructor
            ParameterMatrixGenerator();
            ParameterMatrixGenerator(const ParameterMatrixGenerator& source);
            virtual ~ParameterMatrixGenerator();

            // assignment operator
            ParameterMatrixGenerator& operator = (const ParameterMatrixGenerator& source);

            // generate and return a populated ParameterMatrix
            virtual ParameterMatrix Generate() const = 0;

            // polymorphic copy
            virtual std::unique_ptr<ParameterMatrixGenerator> Clone() const = 0;
        };

        // generates a parameter matrix from hardcoded column specifications and rows
        class HardcodedMatrixGenerator : public ParameterMatrixGenerator {
        private:
            std::vector<OptionParameter> m_columns;
            std::vector<std::vector<double>> m_rows;

        public:
            HardcodedMatrixGenerator(const std::vector<OptionParameter>& columns,
                                     const std::vector<std::vector<double>>& rows);
            HardcodedMatrixGenerator(const HardcodedMatrixGenerator& source);
            ~HardcodedMatrixGenerator();

            HardcodedMatrixGenerator& operator = (const HardcodedMatrixGenerator& source);

            ParameterMatrix Generate() const;
            std::unique_ptr<ParameterMatrixGenerator> Clone() const;
        };

        // generates a parameter matrix by sweeping one parameter along a uniform mesh
        class MeshMatrixGenerator : public ParameterMatrixGenerator {
        private:
            std::vector<OptionParameter> m_columns;
            std::vector<double> m_baseValues;
            OptionParameter m_meshParam;
            double m_start;
            double m_end;
            double m_step;

        public:
            MeshMatrixGenerator(const std::vector<OptionParameter>& columns,
                                const std::vector<double>& baseValues,
                                OptionParameter meshParam,
                                double start,
                                double end,
                                double step);
            MeshMatrixGenerator(const MeshMatrixGenerator& source);
            ~MeshMatrixGenerator();

            MeshMatrixGenerator& operator = (const MeshMatrixGenerator& source);

            ParameterMatrix Generate() const;
            std::unique_ptr<ParameterMatrixGenerator> Clone() const;
        };

        // generates a parameter matrix by reading rows from a CSV or whitespace-delimited file
        class FileMatrixGenerator : public ParameterMatrixGenerator {
        private:
            std::string m_filePath;
            std::vector<OptionParameter> m_columns;
            bool m_hasHeader;

        public:
            // reads column names from the first line of the file
            FileMatrixGenerator(const std::string& filePath);

            // uses explicit column definitions (no header line expected)
            FileMatrixGenerator(const std::string& filePath,
                                const std::vector<OptionParameter>& columns);
            FileMatrixGenerator(const FileMatrixGenerator& source);
            ~FileMatrixGenerator();

            FileMatrixGenerator& operator = (const FileMatrixGenerator& source);

            ParameterMatrix Generate() const;
            std::unique_ptr<ParameterMatrixGenerator> Clone() const;
        };

        // generates a parameter matrix of random option parameter sets within specified bounds
        class RandomMatrixGenerator : public ParameterMatrixGenerator {
        private:
            std::vector<OptionParameter> m_columns;
            std::vector<double> m_minBounds;
            std::vector<double> m_maxBounds;
            std::size_t m_rowCount;
            unsigned int m_seed;

        public:
            RandomMatrixGenerator(const std::vector<OptionParameter>& columns,
                                  const std::vector<double>& minBounds,
                                  const std::vector<double>& maxBounds,
                                  std::size_t rowCount,
                                  unsigned int seed = 42);
            RandomMatrixGenerator(const RandomMatrixGenerator& source);
            ~RandomMatrixGenerator();

            RandomMatrixGenerator& operator = (const RandomMatrixGenerator& source);

            ParameterMatrix Generate() const;
            std::unique_ptr<ParameterMatrixGenerator> Clone() const;
        };

        // generates a parameter matrix by reading user input from console or any input stream
        class ConsoleMatrixGenerator : public ParameterMatrixGenerator {
        private:
            std::vector<OptionParameter> m_columns;
            std::istream* m_input;
            std::ostream* m_output;

        public:
            ConsoleMatrixGenerator(const std::vector<OptionParameter>& columns,
                                   std::istream& input = std::cin,
                                   std::ostream* output = &std::cout);
            ConsoleMatrixGenerator(const ConsoleMatrixGenerator& source);
            ~ConsoleMatrixGenerator();

            ConsoleMatrixGenerator& operator = (const ConsoleMatrixGenerator& source);

            ParameterMatrix Generate() const;
            std::unique_ptr<ParameterMatrixGenerator> Clone() const;
        };

    }
}

#endif
