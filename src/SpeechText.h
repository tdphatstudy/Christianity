#pragma once
#include <QString>

// Produces a narration copy only. Never use its offsets for PDF annotations.
QString cleanSpeechText(const QString &source);
