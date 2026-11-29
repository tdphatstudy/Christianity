#include "SpeechController.h"
#include "SpeechText.h"
#include <QRegularExpression>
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
bool supportsLanguage(const QVariantMap &profile, const QLocale &locale)
{
    const auto languages = profile.value("languages").toStringList();
    return languages.isEmpty() ? QLocale(profile.value("locale").toString()).language() == locale.language()
                               : languages.contains(locale.bcp47Name().section('-', 0, 0));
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
    connect(&sleepTimer, &QTimer::timeout, this, [this] {
        stop();
        emit timedOut();
    });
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
        sleepLeft = sleepTimer.isActive() ? sleepTimer.remainingTime() : 0;
        sleepTimer.stop();
        const bool wasPreview = demo;
        demo = false;
        if (!wasPreview)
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

QList<SpeechSegment> SpeechController::segmentText(const QString &text, int maximum)
{
    maximum = qBound(64, maximum, 700);
    QList<SpeechSegment> result;
    QTextBoundaryFinder sentences(QTextBoundaryFinder::Sentence, text);
    int start = 0;
    while (start < text.size())
    {
        sentences.setPosition(start);
        int end = sentences.toNextBoundary();
        if (end < 0)
            end = text.size();
        while (end - start > maximum)
        {
            int cut = start + maximum;
            while (cut > start + maximum / 2 && !text[cut].isSpace())
                --cut;
            if (cut <= start + maximum / 2)
            {
                QTextBoundaryFinder graphemes(QTextBoundaryFinder::Grapheme, text);
                graphemes.setPosition(start + maximum);
                cut = graphemes.isAtBoundary() ? start + maximum : graphemes.toPreviousBoundary();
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
    // Keep adjacent sentences together for the synthesizer's own prosody.
    // Retain exact offsets and paragraph boundaries; never rewrite prayer words.
    QList<SpeechSegment> passages;
    for (const auto &sentence : result)
    {
        if (!passages.isEmpty())
        {
            auto &last = passages.last();
            const int end = sentence.offset + sentence.text.size();
            const int previousEnd = last.offset + last.text.size();
            const auto gap = text.mid(previousEnd, sentence.offset - previousEnd);
            if (end - last.offset <= maximum && !gap.contains(QRegularExpression("\\n\\s*\\n")))
            {
                last.text = text.mid(last.offset, end - last.offset);
                continue;
            }
        }
        passages.append(sentence);
    }
    return passages;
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
QVariantList SpeechController::voiceChoices() const
{
    const auto all = voices();
    QVariantList curated;
    int best = 0;
    for (int i = 0; i < all.size(); ++i)
    {
        auto voice = all[i].toMap();
        if (!voice.value("curated").toBool() || !supportsLanguage(voice, wanted))
            continue;
        const int tier = voice.value("tier", 1).toInt();
        if (tier < best)
            continue;
        if (tier > best)
            curated.clear();
        best = tier;
        voice["backendIndex"] = i;
        curated.append(voice);
    }
    if (!curated.isEmpty())
        return curated;
    QVariantList fallback;
    for (int i = 0; i < all.size(); ++i)
    {
        auto voice = all[i].toMap();
        voice["backendIndex"] = i;
        fallback.append(voice);
    }
    return fallback;
}
void SpeechController::warmUp()
{
    if (!running && usingNeural() && languageMatched())
        neural.warmUp(selected - installed.size(), configuredRate);
}
int SpeechController::passageLength() const
{
    // Short passages start sooner; the next one is prepared while this one plays.
    const auto name = engineName();
    return name == "korva" ? 150 : name == "supertonic3" ? 180 : 700;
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
        return supportsLanguage(neural.voices()[selected - installed.size()].toMap(), wanted);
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
    int best = -1;
    for (int i = 0; i < packs.size(); ++i)
    {
        const auto pack = packs[i].toMap();
        if (!supportsLanguage(pack, wanted))
            continue;
        // A higher tier is a better narrator for this language; "recommended" breaks ties.
        const int rank = pack.value("tier", 1).toInt() * 2 + (pack.value("recommended").toBool() ? 1 : 0);
        if (rank > best)
        {
            best = rank;
            firstMatch = i;
        }
        if (pack["id"].toString() == preference)
            preferredMatch = i;
    }
    const int tier = firstMatch < 0 ? 1 : packs[firstMatch].toMap().value("tier", 1).toInt();
    const auto migrationKey = "speech/curatedVoice/" + wanted.bcp47Name() +
                              (tier > 1 ? "-tier" + QString::number(tier) : QString());
    if (firstMatch >= 0 && packs[firstMatch].toMap().value("recommended").toBool() &&
        !settings.value(migrationKey, false).toBool())
    {
        preferredMatch = firstMatch;
        settings.setValue("speech/voice/" + wanted.bcp47Name(), packs[firstMatch].toMap().value("id"));
        settings.setValue(migrationKey, true);
        settings.sync();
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
    upcoming.clear();
    sleepLeft = 0;
    if (!canRead())
        message = "No matching installed voice. Choose an installed voice explicitly or install one for this "
                  "language.";
    else if (text.size() > 200000)
        message = "This page is too long. Select a shorter passage to read.";
    else if ((segments = segmentText(cleanSpeechText(text), passageLength())).isEmpty())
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
bool SpeechController::preview(const QString &text)
{
    auto sample = cleanSpeechText(text);
    if (sample.size() > 240)
    {
        const auto boundary = sample.lastIndexOf(' ', 240);
        sample = sample.left(boundary > 80 ? boundary : 240);
        if (!sample.isEmpty() && sample.back().isHighSurrogate())
            sample.chop(1);
    }
    const bool started = read(sample);
    demo = started;
    emit changed();
    return started;
}
bool SpeechController::continueWith(const QString &text)
{
    const int remaining = sleepLeft;
    const bool started = read(text);
    if (started && sleepSetting > 0 && remaining > 0)
        sleepTimer.start(remaining);
    return started;
}
void SpeechController::setUpcoming(const QString &text)
{
    upcoming = text;
    if (running && cursor + 1 >= segments.size())
        prepareUpcoming();
}
void SpeechController::prepareUpcoming()
{
    if (!usingNeural() || upcoming.isEmpty())
        return;
    const auto following = segmentText(cleanSpeechText(upcoming), passageLength());
    if (!following.isEmpty())
        neural.prefetch(following.first().text, selected - installed.size(), configuredRate,
                        wanted.bcp47Name());
}
void SpeechController::speakSegment()
{
    if (!running || cursor < 0 || cursor >= segments.size())
        return;
    seenSpeaking = false;
    if (usingNeural())
    {
        const int voice = selected - installed.size();
        neural.generate(segments[cursor].text, voice, configuredRate, configuredVolume, true,
                        wanted.bcp47Name());
        if (running && cursor + 1 < segments.size())
            neural.prefetch(segments[cursor + 1].text, voice, configuredRate, wanted.bcp47Name());
        else if (running)
            prepareUpcoming();
    }
    else
        engine.say(textForEngine(segments[cursor].text, engine.engine()));
    emit changed();
}
void SpeechController::stop()
{
    demo = false;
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
