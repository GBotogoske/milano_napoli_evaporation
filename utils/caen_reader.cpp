#include <iostream>
#include <fstream>
#include <vector>
#include <cstdint>
#include <string>


struct CAENWaveformEvent 
{
    uint32_t eventSizeBytes = 0;
    uint32_t boardId = 0;
    uint32_t pattern = 0;
    uint32_t channel = 0;
    uint32_t eventCounter = 0;
    uint32_t triggerTimeTag = 0;

    uint64_t triggerTimeTagCorrected = 0;
    double triggerTime_us = 0.0;

    std::vector<uint16_t> adc;
};

class CAENWaveDumpReader {
public:
    explicit CAENWaveDumpReader(const std::string& filename)
        : file(filename, std::ios::binary)
    {
        if (!file.is_open()) {
            throw std::runtime_error("Could not open file: " + filename);
        }
    }

    bool readNext(CAENWaveformEvent& ev) {
        uint32_t h[6];

        file.read(reinterpret_cast<char*>(h), sizeof(h));

        if (!file) return false;

        ev.eventSizeBytes = h[0];
        ev.boardId        = h[1];
        ev.pattern        = h[2];
        ev.channel        = h[3];
        ev.eventCounter   = h[4];
        ev.triggerTimeTag = h[5];

        if (ev.eventSizeBytes < 24) {
            throw std::runtime_error("Invalid event size");
        }

        uint32_t nSamples = (ev.eventSizeBytes - 24) / 2;

        ev.adc.resize(nSamples);

        file.read(reinterpret_cast<char*>(ev.adc.data()), nSamples * sizeof(uint16_t));

        if (!file) return false;

        if (firstEvent) {
            oldTimeTag = ev.triggerTimeTag;
            firstEvent = false;
        } else {
            if (ev.triggerTimeTag < oldTimeTag) {
                rolloverCounter++;
            }
            oldTimeTag = ev.triggerTimeTag;
        }

        ev.triggerTimeTagCorrected =
            static_cast<uint64_t>(ev.triggerTimeTag)
            + rolloverCounter * static_cast<uint64_t>(1ULL << 31);

        ev.triggerTime_us = ev.triggerTimeTagCorrected * 8e-3;

        return true;
    }

private:
    std::ifstream file;
    bool firstEvent = true;
    uint32_t oldTimeTag = 0;
    uint64_t rolloverCounter = 0;
};

long long count_caen_events(const char* input)
{
    std::ifstream file(input, std::ios::binary);

    if (!file.is_open()) {
        std::cout << "Could not open file to count events: " << input << std::endl;
        return -1;
    }

    long long nEvents = 0;
    uint32_t h[6];

    while (file.read(reinterpret_cast<char*>(h), sizeof(h))) {
        uint32_t eventSizeBytes = h[0];

        if (eventSizeBytes < 24) {
            std::cout << "Invalid event size while counting: "
                      << eventSizeBytes << std::endl;
            break;
        }

        std::streamoff waveformBytes =
            static_cast<std::streamoff>(eventSizeBytes) - 24;

        file.seekg(waveformBytes, std::ios::cur);

        if (!file) break;

        nEvents++;
    }

    return nEvents;
}