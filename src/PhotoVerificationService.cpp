#include "PhotoVerificationService.h"
#include <algorithm>
#include <cctype>
#include <cstring>
#include <exception>
#include <filesystem>
#include <fstream>

namespace {
std::string toLower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

bool hasImageExt(const std::string& path) {
    const auto dot = path.find_last_of('.');
    if (dot == std::string::npos) return false;
    const std::string ext = toLower(path.substr(dot));
    return ext == ".jpg" || ext == ".jpeg" || ext == ".png";
}

VerificationResult reject(const std::string& message) {
    VerificationResult r;
    r.status = VerificationStatus::Rejected;
    r.provider = "local";
    r.message = message;
    return r;
}
}

VerificationResult PhotoVerificationService::validateFile(const std::string& imagePath) {
    if (imagePath.empty())
        return reject("@photo.none");
    if (!hasImageExt(imagePath))
        return reject("@photo.ext");

    std::ifstream f(std::filesystem::u8path(imagePath), std::ios::binary);
    if (!f.good())
        return reject("@photo.open");

    f.seekg(0, std::ios::end);
    const long long size = static_cast<long long>(f.tellg());
    f.seekg(0, std::ios::beg);
    if (size <= 0)
        return reject("@photo.empty");
    if (size > kMaxImageBytes)
        return reject("@photo.big");

    unsigned char head[8] = {0};
    f.read(reinterpret_cast<char*>(head), sizeof(head));
    const std::streamsize got = f.gcount();

    static const unsigned char kJpeg[3] = {0xFF, 0xD8, 0xFF};
    static const unsigned char kPng[8] = {0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A};
    const bool isJpeg = got >= 3 && std::memcmp(head, kJpeg, 3) == 0;
    const bool isPng = got >= 8 && std::memcmp(head, kPng, 8) == 0;
    if (!isJpeg && !isPng)
        return reject("@photo.format");

    VerificationResult ok;
    ok.status = VerificationStatus::Accepted;
    ok.provider = "local";
    ok.message = "@photo.ok";
    return ok;
}

VerificationResult PhotoVerificationService::verify(const std::string& imagePath, const Quest& quest) const {
    VerificationResult local = validateFile(imagePath);
    if (!local.accepted() || !analyzer_)
        return local; // без ШІ достатньо локальної перевірки

    VerificationResult result;
    try {
        result = analyzer_->analyze(imagePath, quest);
    } catch (const std::exception&) {
        result = VerificationResult{};
        result.status = VerificationStatus::Error;
        result.message = "@photo.error";
    } catch (...) {
        result = VerificationResult{};
        result.status = VerificationStatus::Error;
        result.message = "@photo.error";
    }
    if (result.provider.empty())
        result.provider = "ai";

    result.confidence = std::clamp(result.confidence, 0.0, 1.0);
    if (result.status == VerificationStatus::Accepted && result.confidence <= minConfidence_) {
        // ШІ каже "виконано", але недостатньо впевнений — XP не нараховуємо.
        result.status = VerificationStatus::Rejected;
        if (result.message.empty())
            result.message = "@photo.lowconf";
    }
    return result;
}
