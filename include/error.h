#pragma once
#include <string>

class error {
public:
    std::string msg;
    error(const std::string& msg);
};

class errorFile : public error {
public:
    errorFile();
};