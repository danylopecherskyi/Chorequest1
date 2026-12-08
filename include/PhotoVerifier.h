#pragma once
#include "Quest.h"
#include <string>

class PhotoVerifier {
public:
    // Обгортка над PhotoVerificationService (локальна перевірка файлу, пізніше — ШІ).
    bool verify(const std::string& imagePath, const Quest& quest) const;
};
