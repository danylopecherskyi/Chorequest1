#pragma once
#include "Quest.h"
#include <memory>
#include <string>

enum class VerificationStatus {
    Accepted, // фото підтверджує квест
    Rejected, // фото не підходить (не зображення, завелике, ШІ каже "ні")
    Error     // перевірку не вдалося виконати (мережа, ключ API...) — XP не нараховується
};

struct VerificationResult {
    VerificationStatus status = VerificationStatus::Rejected;
    double confidence = 0.0;  // 0..1, заповнює лише ШІ-аналізатор
    std::string message;      // готовий текст для користувача
    std::string provider;     // "local" або назва ШІ-аналізатора

    bool accepted() const { return status == VerificationStatus::Accepted; }
};

// Точка підключення ШІ. Реалізуй analyze() (HTTP-запит до vision-моделі) і передай
// екземпляр у PhotoVerificationService::setAnalyzer(). Файл на цей момент уже пройшов
// локальні перевірки (формат, розмір). Можна кидати винятки — сервіс поверне Error.
//
// Що відправити моделі: зображення з imagePath + запит на кшталт
//   "Чи видно на фото, що виконано: " + quest.title() + ". " + quest.description()
// і розібрати відповідь у VerificationResult (status, confidence, message).
class IPhotoAnalyzer {
public:
    virtual ~IPhotoAnalyzer() = default;
    virtual VerificationResult analyze(const std::string& imagePath, const Quest& quest) = 0;
};

// Єдина точка перевірки фото-підтверджень (GUI і консоль).
// Зараз: локальна перевірка файлу. Після setAnalyzer(): ще й ШІ.
// Виклик синхронний — коли з'явиться мережевий аналізатор, його варто виконувати
// у робочому потоці (у GUI це єдине місце: PhotoDialog::submit).
class PhotoVerificationService {
public:
    static constexpr long long kMaxImageBytes = 15LL * 1024 * 1024;

    void setAnalyzer(std::shared_ptr<IPhotoAnalyzer> analyzer) { analyzer_ = std::move(analyzer); }
    bool hasAnalyzer() const { return analyzer_ != nullptr; }

    // Відповідь ШІ приймається лише коли confidence СТРОГО більша за цей поріг (0..1).
    void setMinConfidence(double value) { minConfidence_ = value; }
    double minConfidence() const { return minConfidence_; }

    VerificationResult verify(const std::string& imagePath, const Quest& quest) const;

    // Лише локальні перевірки: розширення, розмір і сигнатура JPEG/PNG.
    static VerificationResult validateFile(const std::string& imagePath);

private:
    std::shared_ptr<IPhotoAnalyzer> analyzer_;
    double minConfidence_ = 0.70;
};
