#pragma once

#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace notamed::data {

// Base of every error thrown by the data layer. SQLite exceptions never leave data/.
// Messages go to the log, which the doctor may send for support: never put in them what a
// patient's file holds, nor the name of a file the user chose.
class DataError : public std::runtime_error
{
public:
    using std::runtime_error::runtime_error;
};

class NotFoundError : public DataError
{
public:
    using DataError::DataError;
};

// An entity failed its domain validation. `Problem` is the entity's problem enum from
// core (e.g. core::ClientProblem); controllers turn each problem into a field message.
//
//     using InvalidClientError = ValidationError<core::ClientProblem>;
template <typename Problem>
class ValidationError : public DataError
{
public:
    explicit ValidationError(std::vector<Problem> problems)
        : DataError("Validation failed")
        , m_problems(std::move(problems))
    {
    }

    [[nodiscard]] const std::vector<Problem>& problems() const { return m_problems; }

private:
    std::vector<Problem> m_problems;
};

// A file could not be stored: missing or unreadable, unsupported type, too large.
class FileStoreError : public DataError
{
public:
    enum class Reason
    {
        Unreadable,
        UnsupportedType,
        TooLarge,
        CannotWrite,
    };

    FileStoreError(Reason reason, const std::string& message)
        : DataError(message)
        , m_reason(reason)
    {
    }

    [[nodiscard]] Reason reason() const { return m_reason; }

private:
    Reason m_reason;
};

} // namespace notamed::data
