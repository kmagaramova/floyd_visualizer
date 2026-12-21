#include "error.h"

error::error(const std::string& m) : msg(m) {}

errorFile::errorFile() : error("Работа с файлом нарушена!") {}