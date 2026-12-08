#include "GeminiXpEstimator.h"
#include "Localization.h"

#include <QEventLoop>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTimer>
#include <QUrl>

#include <algorithm>
#include <cmath>

namespace {

constexpr int kMinXp = 10;
constexpr int kMaxXp = 200;

QString httpError(int status, const QByteArray& body)
{
    const QString detail = QJsonDocument::fromJson(body).object()
                               .value(QStringLiteral("error")).toObject()
                               .value(QStringLiteral("message")).toString();
    switch (status) {
    case 400:
        if (detail.contains(QStringLiteral("API key"), Qt::CaseInsensitive))
            return Loc::tr("ai.err.badKey");
        break;
    case 401:
    case 403: return Loc::tr("ai.err.denied");
    case 404: return Loc::tr("ai.err.model");
    case 429: return Loc::tr("ai.err.rate");
    default: break;
    }
    if (status >= 500)
        return Loc::tr("ai.err.server").arg(status);
    return detail.isEmpty() ? Loc::tr("ai.err.http").arg(status) : Loc::tr("ai.err.detail").arg(detail);
}

QJsonObject extractJsonObject(const QString& text)
{
    const int start = text.indexOf(QLatin1Char('{'));
    const int end = text.lastIndexOf(QLatin1Char('}'));
    if (start < 0 || end <= start)
        return {};
    return QJsonDocument::fromJson(text.mid(start, end - start + 1).toUtf8()).object();
}

} // namespace

XpEstimate GeminiXpEstimator::estimate(const GeminiConfig& config,
                                       const QString& title,
                                       const QString& description,
                                       const QString& roomName,
                                       const QString& languageName)
{
    XpEstimate result;
    if (!config.usable()) {
        result.error = Loc::tr("ai.err.noKey");
        return result;
    }

    const QString prompt = QStringLiteral(
        "You set the XP reward for a household chore in a gamified chore app.\n"
        "Scale: tiny chores 10-20 XP, easy 20-35, medium 35-55, hard 55-100, "
        "epic (hours of work) 100-200. Judge the effort and time implied by the text.\n\n"
        "Title: %1\nDescription: %2\nRoom: %3\n\n"
        "Respond ONLY with a JSON object, no markdown:\n"
        "{\"xp\": integer between 10 and 200, "
        "\"explanation\": \"one short sentence in %4 explaining the estimate\"}")
        .arg(title, description.isEmpty() ? QStringLiteral("(none)") : description, roomName, languageName);

    const QJsonObject textPart{{QStringLiteral("text"), prompt}};
    const QJsonObject body{
        {QStringLiteral("contents"),
         QJsonArray{QJsonObject{{QStringLiteral("parts"), QJsonArray{textPart}}}}},
        {QStringLiteral("generationConfig"),
         QJsonObject{{QStringLiteral("temperature"), 0.2},
                     {QStringLiteral("responseMimeType"), QStringLiteral("application/json")}}}};

    QNetworkRequest request(QUrl(QStringLiteral("https://generativelanguage.googleapis.com/v1beta/models/%1:generateContent")
                                     .arg(QString::fromLatin1(QUrl::toPercentEncoding(config.model)))));
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    request.setRawHeader("x-goog-api-key", config.apiKey.toUtf8());

    QNetworkAccessManager manager;
    QNetworkReply *reply = manager.post(request, QJsonDocument(body).toJson(QJsonDocument::Compact));

    QEventLoop loop;
    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    QTimer guard;
    guard.setSingleShot(true);
    QObject::connect(&guard, &QTimer::timeout, reply, &QNetworkReply::abort);
    guard.start(config.timeoutSeconds * 1000);
    if (!reply->isFinished()) // відповідь могла прийти ще до exec()
        loop.exec(QEventLoop::ExcludeUserInputEvents);
    guard.stop();

    const int httpStatus = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    const QNetworkReply::NetworkError netError = reply->error();
    const QByteArray responseBytes = reply->readAll();
    const QString netText = reply->errorString();
    reply->deleteLater();

    if (httpStatus >= 400) {
        result.error = httpError(httpStatus, responseBytes);
        return result;
    }
    if (netError == QNetworkReply::OperationCanceledError || netError == QNetworkReply::TimeoutError) {
        result.error = Loc::tr("ai.err.timeout");
        return result;
    }
    if (netError != QNetworkReply::NoError) {
        result.error = Loc::tr("ai.err.network").arg(netText);
        return result;
    }

    const QJsonObject root = QJsonDocument::fromJson(responseBytes).object();
    const QJsonArray candidates = root.value(QStringLiteral("candidates")).toArray();
    QString text;
    if (!candidates.isEmpty()) {
        const QJsonArray parts = candidates.first().toObject()
                                     .value(QStringLiteral("content")).toObject()
                                     .value(QStringLiteral("parts")).toArray();
        for (const QJsonValue& part : parts) {
            const QJsonObject po = part.toObject();
            if (!po.value(QStringLiteral("thought")).toBool())
                text += po.value(QStringLiteral("text")).toString();
        }
    }

    const QJsonObject answer = extractJsonObject(text);
    if (!answer.contains(QStringLiteral("xp"))) {
        result.error = Loc::tr("ai.err.format");
        return result;
    }

    result.xp = std::clamp(static_cast<int>(std::lround(answer.value(QStringLiteral("xp")).toDouble())),
                           kMinXp, kMaxXp);
    result.explanation = answer.value(QStringLiteral("explanation")).toString().trimmed();
    result.ok = true;
    return result;
}
