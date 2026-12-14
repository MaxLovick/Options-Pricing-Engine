/* OptionException.h */

#ifndef OPTIONEXCEPTION_H
#define OPTIONEXCEPTION_H

#include <string>
#include <sstream>

namespace Max {
    namespace Options {

        class OptionException {
        public:
            // virtual destructor
            virtual ~OptionException() {}

            // returns a description of the exception
            virtual std::string GetMessage() const = 0;
        };

        class InvalidOptionTypeException : public OptionException {
        private:
            std::string m_type;

        public:
            // constructor that stores the invalid option type
            InvalidOptionTypeException(const std::string& type) : OptionException(), m_type(type) {
            }

            // returns a message saying the option type is invalid
            std::string GetMessage() const {
                std::stringstream stream;
                stream << "invalid option type '" << m_type << "' (expected 'C' or 'P')";
                return stream.str();
            }
        };

        class InvalidParameterException : public OptionException {
        private:
            std::string m_message;

        public:
            // constructor that stores the validation error message
            InvalidParameterException(const std::string& message) : OptionException(), m_message(message) {
            }

            // returns a message describing the invalid parameter
            std::string GetMessage() const {
                return "invalid option parameter: " + m_message;
            }
        };

        class MatrixDimensionException : public OptionException {
        private:
            std::string m_message;

        public:
            // constructor that stores the matrix dimension error message
            MatrixDimensionException(const std::string& message) : OptionException(), m_message(message) {
            }

            // returns a message describing the matrix dimension mismatch
            std::string GetMessage() const {
                return "matrix dimension error: " + m_message;
            }
        };

        class UnsupportedMetricException : public OptionException {
        private:
            std::string m_message;

        public:
            // constructor that stores the unsupported metric message
            UnsupportedMetricException(const std::string& message) : OptionException(), m_message(message) {
            }

            // returns a message describing the unsupported metric
            std::string GetMessage() const {
                return "unsupported option metric: " + m_message;
            }
        };

    }
}

#endif
