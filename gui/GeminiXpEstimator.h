#pragma once

#include "GeminiPhotoAnalyzer.h" // GeminiConfig

#include <QString>

struct XpEstimate {
    bool ok = false;
    int xp = 0;              // 10..200
    QString explanation;     // коротке пояснення від Gemini (мовою інтерфейсу)
    QString error;           // причина збою, коли ok == false
};

// Текстова оцінка нагороди XP для власного квесту через Gemini.
// Окремий від перевірки фото клас: фото-перевірка не змінюється.
// Виклик синхронний (як і GeminiPhotoAnalyzer): вікно не зависає, але ввід заблокований.
class GeminiXpEstimator {
public:
    static XpEstimate estimate(const GeminiConfig& config,
                               const QString& title,
                               const QString& description,
                               const QString& roomName,
                               const QString& languageName);
};
