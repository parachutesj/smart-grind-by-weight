#include "grinder.h"
#include "../controllers/grind_events.h"
#include "../config/constants.h"
#if DEBUG_ENABLE_LOADCELL_MOCK
#include "mock_hx711_driver.h"
#endif

#ifdef GRINDER_MOTOR_CONTROL_RELAY
// Relay motor control: the grinder motor is switched via a relay on a single GPIO.
// Polarity depends on the relay board: active-high (SSRs, some modules) vs the
// common active-low module. Default is active-high; define GRINDER_RELAY_ACTIVE_LOW
// for active-low boards.
//   ON  = relay closed, motor running
//   OFF = relay open, motor off (also the state held at boot/idle)
// NOTE: the pin floats for ~150ms after power-on/reset before init() runs, so add
// an external resistor to keep the relay OFF during boot: a pull-down for
// active-high boards, a pull-up for active-low boards.
#ifdef GRINDER_RELAY_ACTIVE_LOW
#define GRINDER_RELAY_ON  LOW
#define GRINDER_RELAY_OFF HIGH
#else
#define GRINDER_RELAY_ON  HIGH
#define GRINDER_RELAY_OFF LOW
#endif
#endif

void Grinder::init(int pin) {
    motor_pin = pin;
    grinding = false;
    pulse_active = false;
#ifdef GRINDER_MOTOR_CONTROL_RELAY
    pulse_end_time = 0;
#else
    rmt_initialized = false;
    current_encoder = nullptr;
#endif
    motor_start_time = 0;

    // Initialize background indicator
    background_active = false;
    ui_event_callback = nullptr;

#if DEBUG_ENABLE_LOADCELL_MOCK
    initialized = true;
    return;
#elif defined(GRINDER_MOTOR_CONTROL_RELAY)
    // Drive the relay OFF (motor off) as early as possible.
    pinMode(motor_pin, OUTPUT);
    digitalWrite(motor_pin, GRINDER_RELAY_OFF);
    initialized = true;
#else
    // Initialize RMT for all motor control (both continuous and pulse)
    rmt_tx_channel_config_t tx_chan_config = {
        .gpio_num = (gpio_num_t)motor_pin,
        .clk_src = RMT_CLK_SRC_DEFAULT,
        .resolution_hz = 1000000, // 1MHz resolution = 1µs per tick
        .mem_block_symbols = 64,
        .trans_queue_depth = 4,
    };

    if (rmt_new_tx_channel(&tx_chan_config, &rmt_channel) == ESP_OK) {
        rmt_enable(rmt_channel);
        rmt_initialized = true;
        initialized = true;
    }
#endif
}

void Grinder::start() {
#if DEBUG_ENABLE_LOADCELL_MOCK
    if (!initialized) return;
    MockHX711Driver::notify_grinder_start();
    pulse_active = false;
    grinding = true;
    motor_start_time = millis();
    emit_background_change(true);
    return;
#elif defined(GRINDER_MOTOR_CONTROL_RELAY)
    if (!initialized) return;

    pulse_active = false;
    motor_start_time = millis();

    digitalWrite(motor_pin, GRINDER_RELAY_ON);
    grinding = true;
    emit_background_change(true);
#else
    if (!initialized || !rmt_initialized) return;

    // Reset any active pulse state when using continuous mode
    pulse_active = false;
    motor_start_time = millis();

    // Clean up any existing encoder
    if (current_encoder) {
        rmt_del_encoder(current_encoder);
        current_encoder = nullptr;
    }

    // Create copy encoder for raw symbol data
    rmt_copy_encoder_config_t encoder_config = {};

    if (rmt_new_copy_encoder(&encoder_config, &current_encoder) != ESP_OK) {
        return;
    }

    // Use RMT infinite loop for continuous grinding
    rmt_symbol_word_t continuous_data[1];
    continuous_data[0].duration0 = 32767; // Maximum 15-bit duration per symbol (~32ms at 1MHz)
    continuous_data[0].level0 = 1; // HIGH
    continuous_data[0].duration1 = 0;
    continuous_data[0].level1 = 0;

    rmt_transmit_config_t tx_config = {
        .loop_count = -1, // Infinite loop
    };

    rmt_transmit(rmt_channel, current_encoder, continuous_data, sizeof(continuous_data), &tx_config);
    grinding = true;
    emit_background_change(true);
#endif
}

void Grinder::stop() {
#if DEBUG_ENABLE_LOADCELL_MOCK
    if (!initialized) return;
    MockHX711Driver::notify_grinder_stop();
    grinding = false;
    pulse_active = false;
    emit_background_change(false);
    return;
#elif defined(GRINDER_MOTOR_CONTROL_RELAY)
    if (!initialized) return;

    digitalWrite(motor_pin, GRINDER_RELAY_OFF);
    grinding = false;
    pulse_active = false;
    emit_background_change(false);
#else
    if (!initialized || !rmt_initialized) return;

    // Stop RMT transmission (works for both infinite loop and finite pulses)
    rmt_disable(rmt_channel);
    rmt_enable(rmt_channel); // Re-enable for next operation

    // Clean up current encoder
    if (current_encoder) {
        rmt_del_encoder(current_encoder);
        current_encoder = nullptr;
    }

    grinding = false;
    pulse_active = false;
    emit_background_change(false);
#endif
}

void Grinder::start_pulse_rmt(uint32_t duration_ms) {
#if DEBUG_ENABLE_LOADCELL_MOCK
    if (!initialized) return;
    MockHX711Driver::notify_pulse(duration_ms);
    pulse_active = true;
    grinding = true;
    motor_start_time = millis();
    emit_background_change(true);
    return;
#elif defined(GRINDER_MOTOR_CONTROL_RELAY)
    if (!initialized) return;

    motor_start_time = millis();
    pulse_end_time = motor_start_time + duration_ms;

    digitalWrite(motor_pin, GRINDER_RELAY_ON);
    pulse_active = true;
    grinding = true;
    emit_background_change(true);
#else
    if (!initialized || !rmt_initialized) return;

    motor_start_time = millis();

    // Clean up any existing encoder
    if (current_encoder) {
        rmt_del_encoder(current_encoder);
        current_encoder = nullptr;
    }

    // Create copy encoder for raw symbol data
    rmt_copy_encoder_config_t encoder_config = {};

    if (rmt_new_copy_encoder(&encoder_config, &current_encoder) != ESP_OK) {
        return;
    }

    // Create RMT symbols for HIGH pulse + LOW end
    rmt_symbol_word_t pulse_symbols[2];
    uint32_t duration_us = duration_ms * 1000;

    // Handle long durations by using maximum duration and remainder
    if (duration_us <= 32767) {
        // Single symbol for short durations
        pulse_symbols[0].level0 = 1;
        pulse_symbols[0].duration0 = duration_us;
        pulse_symbols[0].level1 = 0;
        pulse_symbols[0].duration1 = 1; // Minimal LOW to end pulse

        rmt_transmit_config_t tx_config = {.loop_count = 0};
        pulse_active = true;
        grinding = true;

        rmt_transmit(rmt_channel, current_encoder, pulse_symbols, sizeof(rmt_symbol_word_t), &tx_config);
        emit_background_change(true);
    } else {
        // For longer durations, use loop_count to repeat
        uint32_t base_duration = 32767; // Max single symbol duration
        uint32_t loop_count = (duration_us / base_duration) - 1; // -1 because first isn't a loop
        uint32_t remainder = duration_us % base_duration;

        pulse_symbols[0].level0 = 1;
        pulse_symbols[0].duration0 = base_duration;
        pulse_symbols[0].level1 = 1;
        pulse_symbols[0].duration1 = remainder > 0 ? remainder : 1;

        pulse_symbols[1].level0 = 0;
        pulse_symbols[1].duration0 = 1; // Minimal LOW to end
        pulse_symbols[1].level1 = 0;
        pulse_symbols[1].duration1 = 0;

        rmt_transmit_config_t tx_config = {.loop_count = (int)loop_count};
        pulse_active = true;
        grinding = true;

        rmt_transmit(rmt_channel, current_encoder, pulse_symbols, sizeof(pulse_symbols), &tx_config);
        emit_background_change(true);
    }
#endif
}

bool Grinder::is_pulse_complete() {
#if DEBUG_ENABLE_LOADCELL_MOCK
    if (!pulse_active) return true;
    if (!MockHX711Driver::is_pulse_active()) {
        pulse_active = false;
        grinding = false;
        emit_background_change(false);
        return true;
    }
    return false;
#elif defined(GRINDER_MOTOR_CONTROL_RELAY)
    if (!pulse_active) return true;

    if ((long)(millis() - pulse_end_time) >= 0) {
        digitalWrite(motor_pin, GRINDER_RELAY_OFF);
        pulse_active = false;
        grinding = false;
        emit_background_change(false);
        return true;
    }

    return false;
#else
    if (!pulse_active) return true;

    // Since RMT handles the pulse timing in hardware, we check the GPIO state
    // as a simple completion indicator
    if (digitalRead(motor_pin) == LOW) {
        pulse_active = false;
        grinding = false;
        emit_background_change(false);
        return true;
    }

    return false;
#endif
}

bool Grinder::is_motor_settled() const {
    // Return true if sufficient time has passed since motor start
    if (motor_start_time == 0) {
        return false;  // Motor has never started
    }
    return (millis() - motor_start_time) >= HW_GRINDER_SETTLING_TIME_MS;
}

void Grinder::set_ui_event_callback(const std::function<void(const GrindEventData&)>& callback) {
    ui_event_callback = callback;
}

void Grinder::emit_background_change(bool active) {
    if (background_active == active) {
        return; // No change
    }

    background_active = active;

    if (ui_event_callback) {
        // Properly initialize all required fields to prevent null pointer crashes
        GrindEventData event_data = {};
        event_data.event = UIGrindEvent::BACKGROUND_CHANGE;
        event_data.phase = GrindPhase::IDLE;  // Safe default
        event_data.current_weight = 0.0f;
        event_data.progress_percent = 0;
        event_data.phase_display_text = "BACKGROUND";  // Safe string for logging
        event_data.show_taring_text = false;
        event_data.background_active = active;

        ui_event_callback(event_data);

        LOG_BLE("[Grinder] Background change: %s\n", active ? "ACTIVE" : "INACTIVE");
    }
}
