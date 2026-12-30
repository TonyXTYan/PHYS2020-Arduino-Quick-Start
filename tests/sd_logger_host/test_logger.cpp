#include "mock_arduino.h"
#include <algorithm>
#include <iostream>

// Arduino's preprocessor supplies forward declarations; the host harness
// supplies the same declarations and includes the actual sketch.
void logToSerialAndSD();
template<typename T> void logToSerialAndSD(T);
template<typename T1, typename T2> void logToSerialAndSD(T1, T2);
#include "../../SDCardDataLogger/SDCardDataLogger.ino"

void reset(bool card=true, bool file=true) {
    myFile = File{};
    events.clear();
    serial_input.clear();
    serial_output.clear();
    card_present = card;
    open_ok = file;
    fail_write = false;
    sd_writes = sensor_reads = sd_flushes = sd_closes = 0;
    setup();
}

void stop_test(char command) {
    reset();
    loop();
    assert(sd_writes > 0 && sd_flushes == 1);
    const int before = sd_writes;
    serial_input = std::string(1, command) + "\r\n";
    loop();
    assert(sd_closes == 1 && sd_writes == before && sd_flushes == 2 && !myFile);
    auto close = std::find(events.begin(), events.end(), "close");
    auto ack = std::find_if(events.begin(), events.end(), [](const auto& s){ return s.find("serial:SD STOPPED") == 0; });
    assert(close != events.end() && ack != events.end() && close < ack);
    const int reads = sensor_reads;
    loop();
    assert(sd_writes == before && sd_closes == 1 && sensor_reads == reads + 1);
    assert(serial_output.find("Tms:1234") != std::string::npos);
    serial_input = "s";
    loop();
    assert(sd_writes == before && sd_closes == 1 && !myFile);
}

int main() {
    stop_test('s');
    stop_test('S');
    reset();
    serial_input = "\r\n";
    loop();
    assert(myFile && sd_writes > 0 && sd_closes == 0);
    // Card missing at startup and file-open error both remain serial-only.
    for (auto mode : {0, 1}) {
        reset(mode != 0, false);
        loop();
        assert(sd_writes == 0 && sd_closes == 0 && sensor_reads == 1);
        assert(serial_output.find("Tms:1234") != std::string::npos);
        serial_input = "s\n";
        loop();
        assert(sd_writes == 0 && sd_closes == 0 && sensor_reads == 2);
        assert(serial_output.find("SD STOPPED") != std::string::npos);
    }

    // A reported write error terminates SD recording and is not retried.
    reset();
    fail_write = true;
    loop();
    assert(sd_closes == 1 && !myFile);
    assert(serial_output.find("SD ERROR") != std::string::npos);
    auto close = std::find(events.begin(), events.end(), "close");
    auto error = std::find_if(events.begin(), events.end(), [](const auto& s){ return s.find("serial:SD ERROR") == 0; });
    assert(close != events.end() && error != events.end() && close < error);
    const int before = sd_writes;
    loop();
    assert(sd_writes == before && sd_closes == 1 && sensor_reads == 2);
    std::cout << "PASS: no card, open failure, lowercase/uppercase stop, write failure, serial-only continuation\n";
}
