#pragma once

#include "PhotoVerificationService.h"

#include <QString>

// Налаштування ШІ-перевірки. Читаються з gemini_config.json (поруч зі збереженням).
// Ключ можна задати і змінною середовища GEMINI_API_KEY (вона має пріоритет над файлом).
struct GeminiConfig {
    bool enabled = true;
    QString apiKey;
    QString model = QStringLiteral("gemini-2.5-flash");
    double minConfidence = 0.70;  // квест зараховується, лише якщо confidence > цього значення
    int timeoutSeconds = 30;
    bool requireAi = false;       // true: без ключа/ШІ квести не зараховуються взагалі

    bool usable() const { return enabled && !apiKey.trimmed().isEmpty(); }

    // Відсутній або битий файл дає значення за замовчуванням (warning — що саме не так).
    static GeminiConfig load(const QString& path, QString *warning = nullptr);
    // Створює шаблон конфігу з порожнім ключем, якщо файлу ще немає.
    static void writeTemplateIfMissing(const QString& path);
};

// ШІ-аналізатор на основі Google Gemini (generateContent, зображення inline_data).
// analyze() синхронний, але мережу чекає у вкладеному QEventLoop без користувацького
// вводу — вікно не «зависає» і не перемальовується криво.
class GeminiPhotoAnalyzer : public IPhotoAnalyzer {
public:
    explicit GeminiPhotoAnalyzer(GeminiConfig config);
    VerificationResult analyze(const std::string& imagePath, const Quest& quest) override;

private:
    GeminiConfig config_;
};
