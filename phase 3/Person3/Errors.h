#pragma once
// Exceptions used by every module.
#include <stdexcept>
#include <string>

namespace cpms {

// Errors a user can understand and fix (bad input, wrong role...). The UI shows the message.
class CpmsError : public std::runtime_error {
public:
    explicit CpmsError(const std::string& message) : std::runtime_error(message) {}
};

class ValidationError : public CpmsError {      // data missing or malformed
public:
    explicit ValidationError(const std::string& message) : CpmsError(message) {}
};

class AuthenticationRequired : public CpmsError {   // nobody is logged in
public:
    explicit AuthenticationRequired(const std::string& message) : CpmsError(message) {}
};

class PermissionDenied : public CpmsError {     // the role may not do this
public:
    explicit PermissionDenied(const std::string& message) : CpmsError(message) {}
};

class NotFoundError : public CpmsError {        // record does not exist
public:
    explicit NotFoundError(const std::string& message) : CpmsError(message) {}
};

// Files/data could not be read or written. NOT a user error: the gate fails closed on it.
class StorageError : public std::runtime_error {
public:
    explicit StorageError(const std::string& message) : std::runtime_error(message) {}
};

}  // namespace cpms
