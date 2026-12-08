#include "PhotoVerifier.h"
#include "PhotoVerificationService.h"

// Тонка обгортка для консольного Game: уся логіка перевірки — у PhotoVerificationService.
bool PhotoVerifier::verify(const std::string& imagePath, const Quest& quest) const {
    static const PhotoVerificationService service;
    return service.verify(imagePath, quest).accepted();
}
