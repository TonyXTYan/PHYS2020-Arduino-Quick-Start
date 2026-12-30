# SD logger verification

From the repository root, compile the real sketch against synthetic Arduino/SD
stubs and run the host regression:

    g++ -std=c++17 -Wall -Wextra -Werror -I tests/sd_logger_host tests/sd_logger_host/test_logger.cpp -o /tmp/sd-logger-test
    /tmp/sd-logger-test

The test exercises absent SD card, failed file open, upper/lowercase stop
commands, acknowledgement after close, no later SD writes, and detected
write errors. Sensor and serial input are synthetic. This is not a physical
card or filesystem test.

Also compile the actual Nano sketch with Arduino CLI (no upload):

    arduino-cli core install arduino:avr@1.8.8
    arduino-cli lib install "Adafruit BusIO@1.17.4" "Adafruit Unified Sensor@1.2.0" "SD@1.3.0" "Adafruit ADXL345@1.3.4"
    arduino-cli compile --fqbn arduino:avr:nano SDCardDataLogger

Compiler version tested: Arduino CLI 1.3.1. The SD library's flush and close
APIs return void; neither the mock nor the actual build can certify physical
card persistence. Power off before removing a stopped card.
