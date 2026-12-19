/**
 * EYEON — MCU 1: ESP32-S CAM Shape Classifier
 * Hardware Hackathon 4.0 (Team 77 / PCB Cupid — rithishr4)
 *
 * Uses the Edge Impulse Arduino library exported from this project:
 *   Project : team77pcbcupid (ID #1197323, Deploy v2)
 *   Input   : 96 x 96 RGB (27,648 features)
 *   Engine  : EON Compiled Int8 TFLite Micro (arena: 256,403 bytes)
 *   Classes : "ball", "cube", "pyramid"
 *
 * Inter-MCU Link to BRAMHASTRA (MCU 2: 38-pin ESP32):
 *   - Default: I2C Master -> BRAMHASTRA J6 (3V3, GND, SCL, SDA)
 *              (ESP32-CAM GPIO14 = SDA, GPIO15 = SCL; adjust if using free pins)
 *   - Optional: UART0 -> BRAMHASTRA J11 (GND, CAM_U0T, CAM_U0R, NC)
 *               NOTE: PULL J12 / J13 JUMPERS ON BRAMHASTRA BEFORE FLASHING!
 *
 * Benchtop note:
 *   Generated to match the uploaded Edge Impulse metadata (model_metadata.h)
 *   and BRAMHASTRA carrier PCB netlist (bramahastra.kicad_pcb). Verify camera
 *   orientation, lighting, and CONFIDENCE_THRESHOLD on your conveyor rig.
 */

#include <Arduino.h>
#include <Wire.h>
#include "esp_camera.h"
#include <team77pcbcupid_inferencing.h>
#include "edge-impulse-sdk/dsp/image/image.hpp"

// ---------------------------------------------------------------------------
// Transport Configuration
// ---------------------------------------------------------------------------
// Set to 1 to send classifications over I2C (J6), 0 to send over UART0 (J11).
#define USE_I2C_LINK          1
#define I2C_SLAVE_ADDR        0x42
#define CAM_I2C_SDA           14     // Free GPIO on AI-Thinker ESP32-CAM (disconnect SD card)
#define CAM_I2C_SCL           15     // Free GPIO on AI-Thinker ESP32-CAM (disconnect SD card)
#define I2C_CLOCK_HZ          100000

#define UART_BAUD             115200

// ---------------------------------------------------------------------------
// Classification & Debounce Parameters
// ---------------------------------------------------------------------------
#define CONFIDENCE_THRESHOLD  0.70f  // Minimum probability (0.0 - 1.0) to accept a label
#define VOTE_FRAMES           2      // Consecutive matching frames required before dispatch
#define DISPATCH_COOLDOWN_MS  1800   // Minimum time (ms) between two reported parts
#define INFERENCE_DELAY_MS    120    // Delay between frames

// AI-Thinker ESP32-CAM Pin Definitions
#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27
#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5
#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22

// Capture buffer (240x240 matches the training dataset resolution)
#define CAM_CAPTURE_W     240
#define CAM_CAPTURE_H     240

// RGB888 staging buffer for Edge Impulse resize -> 96x96
static uint8_t *snapshot_buf = nullptr;
static const size_t SNAPSHOT_BYTES = CAM_CAPTURE_W * CAM_CAPTURE_H * 3;

// Debounce / voting state
static int last_candidate_idx = -1;
static int consecutive_votes = 0;
static unsigned long last_dispatch_ms = 0;

// ---------------------------------------------------------------------------
// Camera Initialization
// ---------------------------------------------------------------------------
static bool init_camera() {
    camera_config_t config;
    config.ledc_channel = LEDC_CHANNEL_0;
    config.ledc_timer   = LEDC_TIMER_0;
    config.pin_d0       = Y2_GPIO_NUM;
    config.pin_d1       = Y3_GPIO_NUM;
    config.pin_d2       = Y4_GPIO_NUM;
    config.pin_d3       = Y5_GPIO_NUM;
    config.pin_d4       = Y6_GPIO_NUM;
    config.pin_d5       = Y7_GPIO_NUM;
    config.pin_d6       = Y8_GPIO_NUM;
    config.pin_d7       = Y9_GPIO_NUM;
    config.pin_xclk     = XCLK_GPIO_NUM;
    config.pin_pclk     = PCLK_GPIO_NUM;
    config.pin_vsync    = VSYNC_GPIO_NUM;
    config.pin_href     = HREF_GPIO_NUM;
    config.pin_sccb_sda = SIOD_GPIO_NUM;
    config.pin_sccb_scl = SIOC_GPIO_NUM;
    config.pin_pwdn     = PWDN_GPIO_NUM;
    config.pin_reset    = RESET_GPIO_NUM;
    config.xclk_freq_hz = 20000000;
    config.pixel_format = PIXFORMAT_JPEG;
    config.frame_size   = FRAMESIZE_240X240;  // Matches 240x240 training images
    config.jpeg_quality = 12;
    config.fb_count     = 1;
    config.fb_location  = CAMERA_FB_IN_PSRAM;
    config.grab_mode    = CAMERA_GRAB_WHEN_EMPTY;

    esp_err_t err = esp_camera_init(&config);
    if (err != ESP_OK) {
        Serial.printf("[ERR] Camera init failed: 0x%x\n", err);
        return false;
    }

    sensor_t *s = esp_camera_sensor_get();
    if (s != nullptr) {
        s->set_vflip(s, 0);
        s->set_hmirror(s, 0);
        s->set_brightness(s, 0);
        s->set_contrast(s, 1);
    }
    return true;
}

// ---------------------------------------------------------------------------
// Frame Capture & Edge Impulse Signal Callback
// ---------------------------------------------------------------------------
static bool capture_rgb888() {
    camera_fb_t *fb = esp_camera_fb_get();
    if (!fb) {
        Serial.println("[ERR] Camera capture failed");
        return false;
    }

    bool converted = fmt2rgb888(fb->buf, fb->len, PIXFORMAT_JPEG, snapshot_buf);
    esp_camera_fb_return(fb);
    if (!converted) {
        Serial.println("[ERR] JPEG -> RGB888 conversion failed");
        return false;
    }

    // Resize 240x240 -> 96x96 (EI_CLASSIFIER_INPUT_WIDTH x HEIGHT) in-place
    if (CAM_CAPTURE_W != EI_CLASSIFIER_INPUT_WIDTH ||
        CAM_CAPTURE_H != EI_CLASSIFIER_INPUT_HEIGHT) {
        ei::image::processing::crop_and_interpolate_rgb888(
            snapshot_buf,
            CAM_CAPTURE_W,
            CAM_CAPTURE_H,
            snapshot_buf,
            EI_CLASSIFIER_INPUT_WIDTH,
            EI_CLASSIFIER_INPUT_HEIGHT
        );
    }
    return true;
}

static int ei_get_image_data(size_t offset, size_t length, float *out_ptr) {
    size_t pixel_ix = offset * 3;
    size_t pixels_left = length;
    size_t out_ix = 0;

    while (pixels_left != 0) {
        // Pack RGB888 pixel into 0xRRGGBB float as expected by Edge Impulse
        uint32_t pixel = (snapshot_buf[pixel_ix + 2] << 16) |
                         (snapshot_buf[pixel_ix + 1] << 8)  |
                          snapshot_buf[pixel_ix + 0];
        out_ptr[out_ix++] = (float)pixel;
        pixel_ix += 3;
        pixels_left--;
    }
    return 0;
}

// ---------------------------------------------------------------------------
// Dispatch Result to MCU 2 (BRAMHASTRA 38-pin ESP32)
//   Protocol payload (I2C, 3 bytes):
//     byte 0 : class_id   (0 = ball, 1 = cube, 2 = pyramid)
//     byte 1 : confidence (0 - 100 integer percent)
//     byte 2 : checksum   (byte0 ^ byte1 ^ 0xA5)
//   Protocol payload (UART2, ASCII line):
//     "SORT:<label>,<confidence_pct>\n"
// ---------------------------------------------------------------------------
static void send_classification(uint8_t class_id, const char *label, uint8_t conf_pct) {
#if USE_I2C_LINK
    uint8_t checksum = (class_id ^ conf_pct ^ 0xA5) & 0xFF;
    Wire.beginTransmission(I2C_SLAVE_ADDR);
    Wire.write(class_id);
    Wire.write(conf_pct);
    Wire.write(checksum);
    uint8_t err = Wire.endTransmission();
    Serial.printf("[I2C -> 0x%02X] %s (id=%u, %u%%) err=%u\n",
                  I2C_SLAVE_ADDR, label, class_id, conf_pct, err);
#else
    Serial.printf("SORT:%s,%u\n", label, conf_pct);
#endif
}

// ---------------------------------------------------------------------------
// Arduino Setup & Main Loop
// ---------------------------------------------------------------------------
void setup() {
    Serial.begin(UART_BAUD);
    delay(300);
    Serial.println("\n=== EYEON MCU 1: ESP32-S CAM Classifier ===");
    Serial.printf("Model: %s (ID %d, Deploy v%d)\n",
                  EI_CLASSIFIER_PROJECT_NAME,
                  EI_CLASSIFIER_PROJECT_ID,
                  EI_CLASSIFIER_PROJECT_DEPLOY_VERSION);
    Serial.printf("Input: %dx%d RGB | Classes: %d\n",
                  EI_CLASSIFIER_INPUT_WIDTH,
                  EI_CLASSIFIER_INPUT_HEIGHT,
                  EI_CLASSIFIER_LABEL_COUNT);

#if USE_I2C_LINK
    Wire.begin(CAM_I2C_SDA, CAM_I2C_SCL, I2C_CLOCK_HZ);
    Serial.printf("I2C Master ready (SDA=GPIO%d, SCL=GPIO%d -> BRAMHASTRA J6)\n",
                  CAM_I2C_SDA, CAM_I2C_SCL);
#else
    Serial.println("UART0 link active (115200 baud -> BRAMHASTRA J11)");
#endif

    if (!psramFound()) {
        Serial.println("[WARN] PSRAM not detected; check board config!");
    }

    snapshot_buf = (uint8_t *)ps_malloc(SNAPSHOT_BYTES);
    if (!snapshot_buf) {
        snapshot_buf = (uint8_t *)malloc(SNAPSHOT_BYTES);
    }
    if (!snapshot_buf) {
        Serial.println("[FATAL] Failed to allocate RGB888 buffer!");
        while (true) { delay(1000); }
    }

    if (!init_camera()) {
        Serial.println("[FATAL] Camera init failed. Halting.");
        while (true) { delay(1000); }
    }

    Serial.println("[OK] Ready for conveyor inference.");
}

void loop() {
    if (!capture_rgb888()) {
        delay(INFERENCE_DELAY_MS);
        return;
    }

    ei::signal_t signal;
    signal.total_length = EI_CLASSIFIER_INPUT_WIDTH * EI_CLASSIFIER_INPUT_HEIGHT;
    signal.get_data = &ei_get_image_data;

    ei_impulse_result_t result = { 0 };
    EI_IMPULSE_ERROR err = run_classifier(&signal, &result, false);
    if (err != EI_IMPULSE_OK) {
        Serial.printf("[ERR] run_classifier returned %d\n", err);
        delay(INFERENCE_DELAY_MS);
        return;
    }

    // Find top class
    int best_idx = 0;
    float best_val = 0.0f;
    for (size_t i = 0; i < EI_CLASSIFIER_LABEL_COUNT; i++) {
        if (result.classification[i].value > best_val) {
            best_val = result.classification[i].value;
            best_idx = (int)i;
        }
    }

    const char *best_label = ei_classifier_inferencing_categories[best_idx];
    uint8_t conf_pct = (uint8_t)constrain((int)lroundf(best_val * 100.0f), 0, 100);

    Serial.printf("[INF] %s: %u%% (dsp=%dms, nn=%dms)\n",
                  best_label, conf_pct,
                  result.timing.dsp, result.timing.classification);

    // Confidence gate + consecutive-frame voting + cooldown
    unsigned long now = millis();
    if (best_val >= CONFIDENCE_THRESHOLD) {
        if (best_idx == last_candidate_idx) {
            consecutive_votes++;
        } else {
            last_candidate_idx = best_idx;
            consecutive_votes = 1;
        }

        if (consecutive_votes >= VOTE_FRAMES &&
            (now - last_dispatch_ms) >= DISPATCH_COOLDOWN_MS) {
            send_classification((uint8_t)best_idx, best_label, conf_pct);
            last_dispatch_ms = now;
            consecutive_votes = 0;
        }
    } else {
        last_candidate_idx = -1;
        consecutive_votes = 0;
    }

    delay(INFERENCE_DELAY_MS);
}
