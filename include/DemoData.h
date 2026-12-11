// DemoData.h - optional generator for a SYNTHETIC demonstration CSV.
// This is NOT real network traffic. It exists only so the program can be tried
// immediately. Use a real public dataset (NSL-KDD, UNSW-NB15, CIC-IDS2017) for real evaluation.
#pragma once
#include <QString>

namespace DemoData {
bool generate(const QString& path, int rows, QString* error);
}
