#include "SpeechController.h"
#include "SpeechText.h"
#include <QTextBoundaryFinder>
#include <cmath>

namespace
{
QString nativeEngine(const QString &requested)
{
    if (!requested.isEmpty())
        return requested;
#ifdef Q_OS_WIN
    return "sapi";
#elif defined(Q_OS_MACOS)
    return "darwin";
#else
    const auto engines = QTextToSpeech::availableEngines();
    for (const auto &candidate : {QString("speechd"), QString("flite")})
        if (engines.contains(candidate))
            return candidate;
    return "speechd";
#endif
}
QLocale contentLocale(const QString &language)
{
    if (language == "Tiếng Việt" || language == "vi")
        return QLocale("vi-VN");
    if (language == "English")
        return QLocale("en-US");
    return QLocale(language);
}
} // namespace

SpeechController::SpeechController(QObject *parent, const QString &requested)
    : QObject(parent), engine(nativeEngine(requested)), neural(nullptr, requested.isEmpty())
{
    if (engine.state() != QTextToSpeech::Error)
        installed = engine.findVoices();
    setRate(settings.value("speech/rate", 0).toDouble());
    setVolume(settings.value("speech/volume", .8).toDouble());
    connect(&engine, &QTextToSpeech::stateChanged, this, [this](QTextToSpeech::State state) {
        if (usingNeural())
            return;
        if (state == QTextToSpeech::Speaking)
            seenSpeaking = true;
        if (state == QTextToSpeech::Error)
        {
            running = false;
            message = engine.errorString();
            sleepTimer.stop();
        }
        if (state == QTextToSpeech::Ready && running && seenSpeaking)
        {
            advance();
        }
        emit changed();
    });
    connect(&engine, &QTextToSpeech::errorOccurred, this,
            [this](QTextToSpeech::ErrorReason, const QString &error) {
                if (usingNeural())
                    return;
                running = false;
                message = error;
                sleepTimer.stop();
                emit changed();
            });
    connect(&neural, &PiperEngine::changed, this, &SpeechController::changed);
    connect(&neural, &PiperEngine::finished, this, [this] {
        if (usingNeural() && running)
            advance();
    });
    connect(&neural, &PiperEngine::failed, this, [this](const QString &error) {
        if (!usingNeural())
            return;
        running = false;
        message = error;
        sleepTimer.stop();
        emit changed();
    });
    sleepTimer.setSingleShot(true);
    connect(&sleepTimer, &QTimer::timeout, this, &SpeechController::stop);
    prepareLanguage("en");
}
SpeechController::~SpeechController()
{
    neural.disconnect(this);
    engine.disconnect(this);
    stop();
}
void SpeechController::advance()
{
    seenSpeaking = false;
    if (++cursor >= segments.size())
    {
        running = false;
        cursor = qMax(0, int(segments.size()) - 1);
        sleepTimer.stop();
        emit finished();
    }
    else
    {
        const int token = generation;
        QTimer::singleShot(0, this, [this, token] {
            if (running && generation == token)
                speakSegment();
        });
    }
    emit changed();
}
QString SpeechController::textForEngine(const QString &text, const QString &engine)
{
    // Qt's SAPI backend prepends XML pitch markup and forwards the payload.
    // A document's text must never become SAPI markup or external audio tags.
    return engine == "sapi" ? text.toHtmlEscaped() : text;
}
QString SpeechController::cleanText(const QString &text) const
{
    return cleanSpeechText(text);
}

QList<SpeechSegment> SpeechController::segmentText(const QString &text)
{
    QList<SpeechSegment> result;
    QTextBoundaryFinder sentences(QTextBoundaryFinder::Sentence, text);
    int start = 0;
    while (start < text.size())
    {
        sentences.setPosition(start);
        int end = sentences.toNextBoundary();
        if (end < 0)
            end = text.size();
        while (end - start > 700)
        {
            int cut = start + 700;
            while (cut > start + 350 && !text[cut].isSpace())
                --cut;
            if (cut <= start + 350)
            {
                QTextBoundaryFinder graphemes(QTextBoundaryFinder::Grapheme, text);
                graphemes.setPosition(start + 700);
                cut = graphemes.isAtBoundary() ? start + 700 : graphemes.toPreviousBoundary();
            }
            int first = start, last = cut;
            while (first < last && text[first].isSpace())
                ++first;
            while (last > first && text[last - 1].isSpace())
                --last;
            if (last > first)
                result.append({text.mid(first, last - first), first});
            start = cut;
        }
        int first = start, last = end;
        while (first < last && text[first].isSpace())
            ++first;
        while (last > first && text[last - 1].isSpace())
            --last;
        if (last > first)
            result.append({text.mid(first, last - first), first});
        start = end;
    }
    return result;
}
QVariantList SpeechController::voices() const
{
    QVariantList result;
    for (const auto &voice : installed)
        result.append(QVariantMap{
            {"name", voice.name()},
            {"locale", voice.locale().bcp47Name()},
            {"label", (voice.name().isEmpty() ? voice.locale().nativeLanguageName() : voice.name()) + " · " +
                          voice.locale().bcp47Name()}});
    result.append(neural.voices());
    return result;
}
bool SpeechController::available() const
{
    return !neural.voices().isEmpty() ||
           (!installed.isEmpty() && engine.state() != QTextToSpeech::Error &&
            engine.engineCapabilities().testFlag(QTextToSpeech::Capability::Speak));
}
bool SpeechController::languageMatched() const
{
    if (usingNeural())
        return QLocale(neural.voices()[selected - installed.size()].toMap()["locale"].toString())
                   .language() == wanted.language();
    return selected >= 0 && selected < installed.size() &&
           installed[selected].locale().language() == wanted.language();
}
bool SpeechController::canPause() const
{
    return usingNeural() || engine.engineCapabilities().testFlag(QTextToSpeech::Capability::PauseResume);
}
void SpeechController::prepareLanguage(const QString &language)
{
    const auto locale = contentLocale(language);
    if (locale == wanted && selected >= 0)
        return;
    stop();
    wanted = locale;
    manualVoice = false;
    selected = -1;
    const auto preference = settings.value("speech/voice/" + wanted.bcp47Name()).toString();
    for (int i = 0; i < installed.size(); ++i)
    {
        if (installed[i].locale().language() != wanted.language())
            continue;
        if (selected < 0 || installed[i].locale() == wanted)
            selected = i;
        if (installed[i].name() == preference)
        {
            selected = i;
            break;
        }
    }
    const auto packs = neural.voices();
    int firstMatch = -1;
    int preferredMatch = -1;
    for (int i = 0; i < packs.size(); ++i)
    {
        const auto pack = packs[i].toMap();
        if (QLocale(pack["locale"].toString()).language() != wanted.language())
            continue;
        if (firstMatch < 0)
            firstMatch = i;
        if (pack["id"].toString() == preference)
            preferredMatch = i;
    }
    if (preferredMatch >= 0)
        selected = installed.size() + preferredMatch;
    else if (firstMatch >= 0 && (preference.isEmpty() || selected < 0))
        selected = installed.size() + firstMatch;
    if (selected >= 0 && !usingNeural())
    {
        engine.setLocale(installed[selected].locale());
        engine.setVoice(installed[selected]);
    }
    emit changed();
}
void SpeechController::setVoiceIndex(int index)
{
    if (index < 0 || index >= voices().size())
        return;
    stop();
    selected = index;
    manualVoice = true;
    if (usingNeural())
        settings.setValue("speech/voice/" + wanted.bcp47Name(),
                          neural.voices()[index - installed.size()].toMap()["id"]);
    else
    {
        engine.setLocale(installed[index].locale());
        engine.setVoice(installed[index]);
        settings.setValue("speech/voice/" + wanted.bcp47Name(), installed[index].name());
    }
    emit changed();
}
void SpeechController::setRate(double value)
{
    if (!std::isfinite(value))
        return;
    configuredRate = qBound(-.6, value, .6);
    if (engine.state() != QTextToSpeech::Error)
        engine.setRate(configuredRate);
    settings.setValue("speech/rate", configuredRate);
    emit changed();
}
void SpeechController::setVolume(double value)
{
    if (!std::isfinite(value))
        return;
    configuredVolume = qBound(0., value, 1.);
    neural.setVolume(configuredVolume);
    if (engine.state() != QTextToSpeech::Error)
        engine.setVolume(configuredVolume);
    settings.setValue("speech/volume", configuredVolume);
    emit changed();
}
QString SpeechController::currentText() const
{
    return cursor >= 0 && cursor < segments.size() ? segments[cursor].text : QString();
}
bool SpeechController::read(const QString &text)
{
    stop();
    message.clear();
    if (!canRead())
        message = "No matching installed voice. Choose an installed voice explicitly or install one for this "
                  "language.";
    else if (text.size() > 200000)
        message = "This page is too long. Select a shorter passage to read.";
    else if ((segments = segmentText(cleanSpeechText(text))).isEmpty())
        message = "This page has no readable text layer. OCR is needed for image-only pages.";
    if (!message.isEmpty())
    {
        emit changed();
        return false;
    }
    cursor = 0;
    running = true;
    if (sleepSetting > 0)
        sleepTimer.start(sleepSetting * 60000);
    speakSegment();
    emit changed();
    return true;
}
void SpeechController::speakSegment()
{
    if (!running || cursor < 0 || cursor >= segments.size())
        return;
    seenSpeaking = false;
    if (usingNeural())
        neural.generate(segments[cursor].text, selected - installed.size(), configuredRate, configuredVolume);
    else
        engine.say(textForEngine(segments[cursor].text, engine.engine()));
    emit changed();
}
void SpeechController::stop()
{
    running = false;
    seenSpeaking = false;
    ++generation;
    sleepTimer.stop();
    neural.stop();
    if (engine.state() != QTextToSpeech::Error)
        engine.stop(QTextToSpeech::BoundaryHint::Immediate);
    message.clear();
    emit changed();
}
void SpeechController::pauseResume()
{
    if (!running || !canPause())
        return;
    if (usingNeural())
    {
        neural.pauseResume();
        return;
    }
    if (paused())
        engine.resume();
    else
        engine.pause(QTextToSpeech::BoundaryHint::Immediate);
}
void SpeechController::seek(int index)
{
    if (!running || !canRead() || segments.isEmpty() || index < 0 || index >= segments.size())
        return;
    const int remaining = sleepTimer.remainingTime();
    stop();
    cursor = index;
    running = true;
    if (sleepSetting > 0)
        sleepTimer.start(remaining > 0 ? remaining : sleepSetting * 60000);
    speakSegment();
}
void SpeechController::previous()
{
    seek(cursor - 1);
}
void SpeechController::next()
{
    seek(cursor + 1);
}
void SpeechController::setSleepMinutes(int value)
{
    if (value != 0 && value != 5 && value != 15 && value != 30)
        return;
    sleepSetting = value;
    sleepTimer.stop();
    if (running && value > 0)
        sleepTimer.start(value * 60000);
    emit changed();
}
