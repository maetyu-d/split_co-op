#include "SN76489.h"

#include <algorithm>
#include <array>
#include <cmath>

void SN76489::reset(double sampleRate)
{
    sampleRateHz = std::max(1.0, sampleRate);
    tickAccumulator = 0.0;
    tonePeriod = { 0x100, 0x100, 0x100 };
    toneCounter = { 1, 1, 1 };
    attenuation = { 0x0f, 0x0f, 0x0f, 0x0f };
    toneOut = { true, true, true };
    noiseCounter = 1;
    noiseControl = 0x00;
    noiseShift = 0x4000;
    noiseOut = true;
    latchedChannel = 0;
    latchedIsAttenuation = false;
}

void SN76489::setSampleRate(double sampleRate)
{
    sampleRateHz = std::max(1.0, sampleRate);
}

void SN76489::write(uint8_t value)
{
    if ((value & 0x80u) != 0u)
    {
        latchedChannel = static_cast<uint8_t>((value >> 5) & 0x03u);
        latchedIsAttenuation = ((value >> 4) & 0x01u) != 0;
        const uint8_t nibble = static_cast<uint8_t>(value & 0x0fu);

        if (latchedIsAttenuation)
        {
            attenuation[latchedChannel] = nibble & 0x0fu;
        }
        else if (latchedChannel < 3u)
        {
            tonePeriod[latchedChannel] = (tonePeriod[latchedChannel] & 0x3f0) | static_cast<int>(nibble);
            if (tonePeriod[latchedChannel] == 0)
                tonePeriod[latchedChannel] = 1;
        }
        else
        {
            noiseControl = static_cast<uint8_t>(nibble & 0x07u);
            noiseShift = 0x4000;
        }
        return;
    }

    const uint8_t payload = static_cast<uint8_t>(value & 0x3fu);
    if (latchedIsAttenuation)
    {
        attenuation[latchedChannel] = payload & 0x0fu;
    }
    else if (latchedChannel < 3u)
    {
        tonePeriod[latchedChannel] = (tonePeriod[latchedChannel] & 0x00f) | (static_cast<int>(payload) << 4);
        if (tonePeriod[latchedChannel] == 0)
            tonePeriod[latchedChannel] = 1;
    }
    else
    {
        noiseControl = payload & 0x07u;
        noiseShift = 0x4000;
    }
}

int SN76489::levelToAttenuation(double level)
{
    const auto x = std::clamp(level, 0.0, 1.0);
    const int att = static_cast<int>(std::round((1.0 - x) * 15.0));
    return std::clamp(att, 0, 15);
}

void SN76489::setTone(int channel, double freqHz, double level, bool gate)
{
    if (channel < 0 || channel > 2)
        return;

    const auto hz = std::max(1.0, freqHz);
    int period = static_cast<int>(std::round(psgClockHz / (32.0 * hz)));
    period = std::clamp(period, 1, 0x3ff);

    write(static_cast<uint8_t>(0x80u | (channel << 5) | (period & 0x0f)));
    write(static_cast<uint8_t>((period >> 4) & 0x3f));

    const int att = gate ? levelToAttenuation(level) : 0x0f;
    write(static_cast<uint8_t>(0x90u | (channel << 5) | (att & 0x0f)));
}

void SN76489::setNoise(double freqHz, double level, bool gate, bool periodic)
{
    int rateBits = 0x03;
    if (freqHz <= 220.0)
        rateBits = 0x00;
    else if (freqHz <= 900.0)
        rateBits = 0x01;
    else if (freqHz <= 2200.0)
        rateBits = 0x02;

    const uint8_t control = static_cast<uint8_t>((periodic ? 0x00u : 0x04u) | static_cast<uint8_t>(rateBits & 0x03));
    write(static_cast<uint8_t>(0xe0u | control));
    const int att = gate ? levelToAttenuation(level) : 0x0f;
    write(static_cast<uint8_t>(0xf0u | (att & 0x0f)));
}

int SN76489::noisePeriodTicks() const
{
    const int rate = noiseControl & 0x03;
    if (rate == 0)
        return 0x10;
    if (rate == 1)
        return 0x20;
    if (rate == 2)
        return 0x40;
    return std::max(1, tonePeriod[2]);
}

void SN76489::clockTick()
{
    for (int ch = 0; ch < 3; ++ch)
    {
        if (--toneCounter[ch] <= 0)
        {
            toneCounter[ch] = std::max(1, tonePeriod[ch]);
            toneOut[ch] = !toneOut[ch];
        }
    }

    if (--noiseCounter <= 0)
    {
        noiseCounter = std::max(1, noisePeriodTicks());
        const bool white = (noiseControl & 0x04) != 0;
        const uint16_t fb = white ? static_cast<uint16_t>((noiseShift ^ (noiseShift >> 3)) & 1u)
                                  : static_cast<uint16_t>(noiseShift & 1u);
        noiseShift = static_cast<uint16_t>((noiseShift >> 1) | (fb << 14));
        if (noiseShift == 0)
            noiseShift = 0x4000;
        noiseOut = (noiseShift & 1u) != 0;
    }
}

float SN76489::renderSample()
{
    tickAccumulator += psgClockHz / sampleRateHz;
    int ticks = static_cast<int>(tickAccumulator);
    tickAccumulator -= static_cast<double>(ticks);
    ticks = std::max(1, ticks);

    for (int i = 0; i < ticks; ++i)
        clockTick();

    static const std::array<double, 16> ampTable = {
        1.000000, 0.794328, 0.630957, 0.501187,
        0.398107, 0.316228, 0.251189, 0.199526,
        0.158489, 0.125893, 0.100000, 0.079433,
        0.063096, 0.050119, 0.039811, 0.0
    };

    double mix = 0.0;
    for (int ch = 0; ch < 3; ++ch)
        mix += (toneOut[ch] ? 1.0 : -1.0) * ampTable[attenuation[ch] & 0x0f];
    mix += (noiseOut ? 1.0 : -1.0) * ampTable[attenuation[3] & 0x0f];

    return static_cast<float>(mix * 0.22);
}
