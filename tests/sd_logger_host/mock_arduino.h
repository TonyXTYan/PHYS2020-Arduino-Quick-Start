#pragma once
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <sstream>
#include <string>
#include <vector>

// Intentionally minimal host stubs: no card, sensor, serial port or hardware.
#define F(s) s
constexpr int A1 = 1;
constexpr int FILE_WRITE = 1;
constexpr int ADXL345_RANGE_16_G = 16;

struct String : std::string {
    using std::string::string;
    String() = default;
    String(const std::string& s) : std::string(s) {}
    explicit String(int n) : std::string(std::to_string(n)) {}
};

inline std::vector<std::string> events;
inline std::string serial_input;
inline std::string serial_output;
inline bool card_present = true;
inline bool open_ok = true;
inline bool fail_write = false;
inline int sd_writes = 0;
inline int sensor_reads = 0;
inline int sd_flushes = 0;
inline int sd_closes = 0;

struct SerialType {
    void begin(unsigned long) {}
    int available() { return static_cast<int>(serial_input.size()); }
    int read() { if (serial_input.empty()) return -1; int v=serial_input.front(); serial_input.erase(0,1); return v; }
    template<class T> std::size_t print(T v) { std::ostringstream s; s << v; serial_output += s.str(); return s.str().size(); }
    std::size_t println() { serial_output += "\n"; return 1; }
    template<class T> std::size_t println(T v) { std::ostringstream s; s << v; events.push_back("serial:"+s.str()); return print(v)+println(); }
};
inline SerialType Serial;

struct File {
    bool active = false;
    bool write_error = false;
    explicit operator bool() const { return active; }
    int getWriteError() const { return write_error; }
    template<class T> std::size_t print(T) {
        assert(active);
        ++sd_writes; events.push_back("write");
        if (fail_write) { write_error = true; return 0; }
        return 1;
    }
    std::size_t println() { return print('\n'); }
    void flush() { if (active) { ++sd_flushes; events.push_back("flush"); } }
    void close() { if (active) { ++sd_closes; events.push_back("close"); active = false; } }
};
struct SDType {
    bool begin(int) { return card_present; }
    bool exists(const String&) { return false; }
    File open(const String&, int) { return File{open_ok, false}; }
};
inline SDType SD;

struct sensors_event_t { struct { float x, y, z; } acceleration; };
struct Adafruit_ADXL345_Unified {
    explicit Adafruit_ADXL345_Unified(int) {}
    bool begin() { return true; }
    void setRange(int) {}
    void getEvent(sensors_event_t* v) { ++sensor_reads; v->acceleration = {1,2,3}; }
};
inline unsigned long millis() { return 1234; }
inline int analogRead(int) { return 512; }
inline void delay(int) {}
