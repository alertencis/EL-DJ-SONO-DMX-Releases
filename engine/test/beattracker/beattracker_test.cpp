/*
  Q Light Controller Plus
  beattracker_test.cpp

  Licensed under the Apache License, Version 2.0 (the "License");
  you may not use this file except in compliance with the License.
  You may obtain a copy of the License at

      http://www.apache.org/licenses/LICENSE-2.0.txt

  Unless required by applicable law or agreed to in writing, software
  distributed under the License is distributed on an "AS IS" BASIS,
  WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
  See the License for the specific language governing permissions and
  limitations under the License.
*/

#include <QTest>
#include <cmath>
#include <random>
#include <vector>

#include "beattracker_test.h"
#include "beattracker.h"

#define FRAME 2048

/** Add a drum hit: a decaying sine */
static void hit(std::vector<double> &sound, double rate, double second, double hz, double level)
{
    const int start = int(second * rate);
    for (int i = 0; i < int(rate * 0.2) && start + i < int(sound.size()); i++)
        sound[start + i] += level * std::exp(-i / (rate * 0.05)) * std::sin(2 * M_PI * hz * i / rate);
}

static std::vector<double> noise(double rate, double seconds, double level)
{
    std::mt19937 random(1);
    std::uniform_real_distribution<double> value(-level, level);
    std::vector<double> sound(size_t(rate * seconds));
    for (double &sample : sound)
        sample = value(random);
    return sound;
}

struct Result
{
    int count = 0;
    double bpm = 0;
    int msSinceBeat = -1;
    double second = 0;
};

static Result listen(BeatTracker &tracker, const std::vector<double> &sound, double rate)
{
    Result result;
    std::vector<int16_t> frame(FRAME);
    for (size_t pos = 0; pos + FRAME <= sound.size(); pos += FRAME)
    {
        for (int i = 0; i < FRAME; i++)
            frame[i] = int16_t(qBound(-1.0, sound[pos + i], 1.0) * 32000);
        tracker.processAudio(frame.data(), FRAME);
        if (tracker.tempo(result.bpm, result.msSinceBeat))
        {
            result.count++;
            result.second = (pos + FRAME) / rate;
        }
    }
    return result;
}

void BeatTracker_Test::tempo_data()
{
    QTest::addColumn<double>("rate");
    QTest::addColumn<double>("bpm");
    QTest::addColumn<double>("expected");
    QTest::addColumn<double>("bass");    // level of the bass between the beats
    QTest::addColumn<double>("noise");

    QTest::newRow("house") << 44100. << 128. << 128. << 0. << 0.02;
    QTest::newRow("offbeat bass") << 44100. << 124. << 124. << 0.4 << 0.02;
    QTest::newRow("noisy") << 44100. << 100. << 100. << 0.2 << 0.15;
    QTest::newRow("slow") << 44100. << 82. << 82. << 0.2 << 0.02;
    QTest::newRow("decimal") << 48000. << 126.5 << 126.5 << 0.2 << 0.02;
    QTest::newRow("fast") << 48000. << 150. << 150. << 0. << 0.02;
    QTest::newRow("drum and bass, half") << 44100. << 174. << 87. << 0. << 0.02;
}

void BeatTracker_Test::tempo()
{
    QFETCH(double, rate);
    QFETCH(double, bpm);
    QFETCH(double, expected);
    QFETCH(double, bass);
    QFETCH(double, noise);

    std::vector<double> sound = ::noise(rate, 20, noise);
    for (double second = 0.1; second < 20; second += 60 / bpm)
    {
        hit(sound, rate, second, 60, 0.7);
        hit(sound, rate, second + 30 / bpm, 110, bass);
    }

    BeatTracker tracker(int(rate), FRAME);
    tracker.setBand(40, 400);
    const Result result = listen(tracker, sound, rate);
    QVERIFY2(result.count > 20, qPrintable(QString::number(result.count)));
    QVERIFY2(std::fabs(result.bpm - expected) < 1, qPrintable(QString::number(result.bpm)));

    // the half of a tempo may be on the other beat
    const double beat = 60 / bpm;
    double error = std::fmod(result.second - result.msSinceBeat / 1000.0 - 0.1, beat);
    if (error > beat / 2)
        error -= beat;
    qDebug() << "bpm" << result.bpm << "error ms" << error * 1000;
    if (bpm == expected)
    {
        QVERIFY(result.msSinceBeat >= 0);
        QVERIFY2(std::fabs(error) < 0.05, qPrintable(QString::number(error)));
    }
}

void BeatTracker_Test::noRhythm_data()
{
    QTest::addColumn<double>("noise");
    QTest::newRow("silence") << 0.;
    QTest::newRow("noise") << 0.5;
}

void BeatTracker_Test::noRhythm()
{
    QFETCH(double, noise);
    BeatTracker tracker(44100, FRAME);
    tracker.setBand(40, 400);
    QCOMPARE(listen(tracker, ::noise(44100, 30, noise), 44100).count, 0);
}

void BeatTracker_Test::tempoChange()
{
    BeatTracker tracker(44100, FRAME);
    tracker.setBand(40, 400);
    foreach (double bpm, QList<double>() << 128. << 100. << 104.)
    {
        std::vector<double> sound = ::noise(44100, 15, 0.02);
        for (double second = 0; second < 15; second += 60 / bpm)
            hit(sound, 44100, second, 60, 0.7);
        const Result result = listen(tracker, sound, 44100);
        QVERIFY2(std::fabs(result.bpm - bpm) < 1, qPrintable(QString::number(result.bpm)));
    }
}

QTEST_APPLESS_MAIN(BeatTracker_Test)
