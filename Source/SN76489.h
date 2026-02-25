#pragma once

#include <array>
#include <cstdint>

class SN76489
{
public:
    void reset(double sampleRate);
    void setSampleRate(double sampleRate);
    void write(uint8_t value);
    float renderSample();

    void setTone(int channel, double freqHz, double level, bool gate);
    void setNoise(double freqHz, double level, bool gate, bool periodic);

private:
    static int levelToAttenuation(double level);
    int noisePeriodTicks() const;
    void clockTick();

    double sampleRateHz = 44100.0;
    double tickAccumulator = 0.0;
    static constexpr double psgClockHz = 3579545.0 / 16.0;

    std::array<int, 3> tonePeriod { 0x100, 0x100, 0x100 };
    std::array<int, 3> toneCounter { 1, 1, 1 };
    std::array<uint8_t, 4> attenuation { 0x0f, 0x0f, 0x0f, 0x0f };
    std::array<bool, 3> toneOut { true, true, true };
    int noiseCounter = 1;
    uint8_t noiseControl = 0x00;
    uint16_t noiseShift = 0x4000;
    bool noiseOut = true;

    uint8_t latchedChannel = 0;
    bool latchedIsAttenuation = false;
};
