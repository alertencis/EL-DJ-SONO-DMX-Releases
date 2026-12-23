/*
  Q Light Controller Plus
  realfft_test.cpp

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
#include <vector>

#include "realfft_test.h"
#include "realfft.h"

void RealFft_Test::sine()
{
    const int size = 2048;
    std::vector<double> input(size);
    std::vector<std::complex<double>> output(size);
    for (int i = 0; i < size; i++)
        input[i] = 0.25 + std::sin(2 * 3.14159265358979323846 * 100 * i / size);

    realFft(input.data(), output.data(), size);

    // a constant is in the first bin, a sine is alone in the bin of its frequency
    for (int i = 0; i <= size / 2; i++)
    {
        const double expected = i == 0 ? size * 0.25 : i == 100 ? size / 2.0 : 0.0;
        QVERIFY(std::abs(std::abs(output[i]) - expected) < 1e-6);
    }
    QVERIFY(output[100].imag() < 0);
}

QTEST_APPLESS_MAIN(RealFft_Test)
