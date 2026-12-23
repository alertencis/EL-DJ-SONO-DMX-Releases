/*
  Q Light Controller Plus
  realfft.h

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

#ifndef REALFFT_H
#define REALFFT_H

#include <complex>
#include <cmath>

/**
 * Discrete Fourier transform of $size real values, $size being a power of two.
 * $output receives the bins from 0 to $size - 1, without normalization.
 */
inline void realFft(const double *input, std::complex<double> *output, int size)
{
    // values are placed in bit-reversed order, then merged two by two
    for (int i = 0, j = 0; i < size; i++)
    {
        output[j] = input[i];
        int bit = size >> 1;
        for (; j & bit; bit >>= 1)
            j ^= bit;
        j ^= bit;
    }

    for (int half = 1; half < size; half *= 2)
    {
        for (int k = 0; k < half; k++)
        {
            const std::complex<double> factor = std::polar(1.0, -3.14159265358979323846 * k / half);
            for (int i = k; i < size; i += half * 2)
            {
                const std::complex<double> odd = output[i + half] * factor;
                output[i + half] = output[i] - odd;
                output[i] += odd;
            }
        }
    }
}

#endif
