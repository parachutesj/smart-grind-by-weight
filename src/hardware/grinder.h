#pragma once
#include <Arduino.h>
#ifndef GRINDER_MOTOR_CONTROL_RELAY
#include <driver/rmt_tx.h>
#include <driver/rmt_encoder.h>
#endif
#include <functional>
#include "../config/constants.h"

// Forward declarations
struct GrindEventData;
enum class UIGrindEvent;

class Grinder {
private:
    int motor_pin;
    bool grinding;
    bool initialized = false;

    // Pulse control
    bool pulse_active;
#ifdef GRINDER_MOTOR_CONTROL_RELAY
    // Relay backend: software-timed pulse end (polarity via GRINDER_RELAY_ON/OFF in grinder.cpp)
    unsigned long pulse_end_time;
#else
    // RMT backend: hardware-timed pulse via the ESP32 RMT peripheral
    rmt_channel_handle_t rmt_channel;
    rmt_encoder_handle_t current_encoder;
    bool rmt_initialized;
    // The asynchronous encoder reads this storage until completion or stop.
    static constexpr size_t kSymbolCount = 32;
    rmt_symbol_word_t symbols[kSymbolCount]{};
#endif

    // Motor settling tracking
    unsigned long motor_start_time;

    // Background indicator state (always compiled in)
    bool background_active;
    std::function<void(const GrindEventData&)> ui_event_callback;

    void emit_background_change(bool active);

public:
    void init(int pin);
    void start();
    void stop();
    
    // Timed motor pulse (non-blocking: poll is_pulse_complete() until true)
    void start_pulse_rmt(uint32_t duration_ms);
    bool is_pulse_complete();
    
    bool is_grinding() const { return grinding; }
    bool is_initialized() const { return initialized; }
    bool is_motor_settled() const;

    // Background indicator setup (always compiled in)
    void set_ui_event_callback(const std::function<void(const GrindEventData&)>& callback);
};
