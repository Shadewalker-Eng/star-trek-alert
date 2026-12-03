#include <Arduino.h>
#include <SPI.h>
#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>
#include <driver/i2s.h>

namespace {
constexpr int Backlight = 21;
constexpr int TouchClock = 25;
constexpr int TouchMiso = 39;
constexpr int TouchMosi = 32;
constexpr int TouchSelect = 33;
constexpr int TouchMinX = 200;
constexpr int TouchMaxX = 3700;
constexpr int TouchMinY = 240;
constexpr int TouchMaxY = 3800;
constexpr int ButtonX = 8;
constexpr int ButtonWidth = 92;
constexpr int ButtonTop = 59;
constexpr int ButtonHeight = 36;
constexpr int ButtonPitch = 42;
constexpr uint32_t CountdownMs = 20000;
constexpr int SampleRate = 16000;
constexpr i2s_port_t AudioPort = I2S_NUM_0;

extern const uint8_t greenStart[] asm("_binary_audio_green_pcm_start");
extern const uint8_t greenEnd[] asm("_binary_audio_green_pcm_end");
extern const uint8_t yellowStart[] asm("_binary_audio_yellow_pcm_start");
extern const uint8_t yellowEnd[] asm("_binary_audio_yellow_pcm_end");
extern const uint8_t redStart[] asm("_binary_audio_red_pcm_start");
extern const uint8_t redEnd[] asm("_binary_audio_red_pcm_end");
extern const uint8_t destructStart[] asm("_binary_audio_destruct_pcm_start");
extern const uint8_t destructEnd[] asm("_binary_audio_destruct_pcm_end");

struct Alert {
    const char* label;
    const char* message;
    const char* caption;
    uint8_t red, green, blue;
    const uint8_t* soundStart;
    const uint8_t* soundEnd;
};

const Alert alerts[] = {
    {"COND GREEN", "CONDITION GREEN", "No Fuckery Found", 27, 173, 7, greenStart, greenEnd},
    {"YELLOW ALERT", "YELLOW ALERT", "Fuckery Possible", 198, 162, 5, yellowStart, yellowEnd},
    {"RED ALERT", "RED ALERT", "Everything's Fucked", 220, 15, 16, redStart, redEnd},
    {"SELF DESTRUCT", "AUTO-DESTRUCT", "", 238, 53, 36, destructStart, destructEnd},
};
constexpr int AlertCount = sizeof(alerts) / sizeof(alerts[0]);
constexpr int DestructAlert = AlertCount - 1;

TFT_eSPI screen;
SPIClass touchBus(VSPI);
XPT2046_Touchscreen touch(TouchSelect);
int selected = 0;
bool captionVisible = false;
uint32_t selectedAt = 0;
uint32_t lastFrameAt = 0;
bool touchHeld = false;
bool audioReady = false;
const uint8_t* audioPosition = nullptr;
const uint8_t* audioEnd = nullptr;

uint16_t shade(const Alert& alert, uint8_t brightness) {
    return screen.color565(alert.red * brightness / 255, alert.green * brightness / 255,
                          alert.blue * brightness / 255);
}

void initAudio() {
    i2s_config_t config{};
    config.mode = static_cast<i2s_mode_t>(I2S_MODE_MASTER | I2S_MODE_TX | I2S_MODE_DAC_BUILT_IN);
    config.sample_rate = SampleRate;
    config.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
    config.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
    config.communication_format = I2S_COMM_FORMAT_STAND_MSB;
    config.intr_alloc_flags = 0;
    config.dma_buf_count = 6;
    config.dma_buf_len = 128;
    config.tx_desc_auto_clear = true;
    if (i2s_driver_install(AudioPort, &config, 0, nullptr) != ESP_OK) return;
    if (i2s_set_dac_mode(I2S_DAC_CHANNEL_LEFT_EN) != ESP_OK) {
        i2s_driver_uninstall(AudioPort);
        return;
    }
    audioReady = true;
}

void playSound(const Alert& alert) {
    if (!audioReady) return;
    i2s_stop(AudioPort);
    i2s_zero_dma_buffer(AudioPort);
    audioPosition = alert.soundStart;
    audioEnd = alert.soundEnd;
    i2s_start(AudioPort);
}

void feedAudio() {
    if (!audioReady) return;
    uint32_t samples[128];
    const size_t available = audioPosition ? audioEnd - audioPosition : 0;
    const size_t count = min(available, sizeof(samples) / sizeof(samples[0]));
    for (size_t i = 0; i < sizeof(samples) / sizeof(samples[0]); ++i) {
        const uint32_t sample = i < count ? audioPosition[i] : 128;
        samples[i] = (sample << 24) | (sample << 8);
    }
    size_t written = 0;
    i2s_write(AudioPort, samples, sizeof(samples), &written, 0);
    if (audioPosition) {
        audioPosition += min(count, written / sizeof(samples[0]));
        if (audioPosition == audioEnd) audioPosition = nullptr;
    }
}

void drawFrame() {
    const Alert& alert = alerts[selected];
    // All three rear LED channels are active-low.
    ledcWrite(0, selected == 0 ? 255 : 0);
    ledcWrite(1, selected == 0 ? 0 : selected == 1 ? 195 : 255);
    ledcWrite(2, 255);
    const uint16_t accent = shade(alert, 255);
    screen.fillScreen(TFT_BLACK);
    screen.setTextFont(1);
    screen.setTextSize(2);
    screen.setTextColor(TFT_WHITE, TFT_BLACK);
    screen.drawString("LCARS", 10, 12);
    screen.setTextColor(accent, TFT_BLACK);
    screen.fillRoundRect(8, 34, 115, 14, 7, shade(alert, 115));
    screen.fillRect(128, 34, 65, 14, shade(alert, 80));
    screen.fillRect(198, 34, 32, 14, shade(alert, 45));
    screen.fillRoundRect(235, 34, 77, 14, 7, shade(alert, 150));
    screen.fillRect(8, 231, 304, 4, shade(alert, 80));
    screen.drawRoundRect(108, 53, 204, 174, 5, shade(alert, 140));

    screen.setTextSize(1);
    for (int i = 0; i < AlertCount; ++i) {
        const Alert& option = alerts[i];
        const int y = ButtonTop + i * ButtonPitch;
        const uint16_t fill = i == selected ? shade(option, 73) : TFT_BLACK;
        screen.fillRoundRect(ButtonX, y, ButtonWidth, ButtonHeight, 5, fill);
        screen.drawRoundRect(ButtonX, y, ButtonWidth, ButtonHeight, 5, shade(option, 210));
        screen.setTextColor(TFT_WHITE, fill);
        screen.drawCentreString(option.label, ButtonX + ButtonWidth / 2, y + 14, 1);
    }

    screen.setTextSize(2);
    screen.setTextColor(TFT_WHITE, TFT_BLACK);
    screen.drawCentreString(alert.message, 210, 112, 1);
    captionVisible = false;
}

void updateCaption(uint32_t elapsed) {
    if (selected == DestructAlert) return;
    const bool visible = selected == 0 || elapsed % 2400 < 1600;
    if (visible == captionVisible) return;
    captionVisible = visible;
    if (visible) {
        const Alert& alert = alerts[selected];
        screen.setTextSize(2);
        screen.setTextColor(shade(alert, 255), TFT_BLACK);
        String caption(alert.caption);
        if (screen.textWidth(caption, 1) > 196) {
            const int split = caption.lastIndexOf(' ');
            screen.drawCentreString(caption.substring(0, split), 210, 137, 1);
            screen.drawCentreString(caption.substring(split + 1), 210, 155, 1);
        } else {
            screen.drawCentreString(caption, 210, 146, 1);
        }
    } else {
        screen.fillRect(112, 137, 196, 34, TFT_BLACK);
    }
}

void drawAnimation(uint32_t elapsed) {
    const Alert& alert = alerts[selected];
    const bool destruct = selected == DestructAlert;
    const uint32_t remaining = elapsed < CountdownMs ? CountdownMs - elapsed : 0;
    const uint32_t tenths = (remaining + 99) / 100;
    const int litSegments = (remaining * 24 + CountdownMs - 1) / CountdownMs;
    const int sweep = (elapsed / 75) % 24;
    screen.startWrite();
    updateCaption(elapsed);
    for (int segment = 0; segment < 24; ++segment) {
        uint8_t brightness = 24;
        if (destruct) {
            if (segment < litSegments) brightness = 220;
        } else {
            const int trail = (sweep + 24 - segment) % 24;
            if (trail < 8) brightness = 255 - trail * 26;
        }
        const uint16_t color = shade(alert, brightness);
        screen.fillRect(126 + segment * 7, 76, 5, 20, color);
        screen.fillRect(287 - segment * 7, 184, 5, 20, color);
    }
    screen.setTextColor(shade(alert, 255), TFT_BLACK);
    if (destruct) {
        char countdown[12];
        snprintf(countdown, sizeof(countdown), "00:%02lu.%lu",
                 static_cast<unsigned long>(tenths / 10),
                 static_cast<unsigned long>(tenths % 10));
        screen.setTextSize(3);
        screen.drawCentreString(countdown, 210, 138, 1);
    }
    screen.endWrite();
}

void checkTouch(uint32_t now) {
    if (!touch.touched()) {
        touchHeld = false;
        return;
    }
    if (touchHeld) return;
    touchHeld = true;
    const TS_Point point = touch.getPoint();
    const int x = map(point.x, TouchMinX, TouchMaxX, 0, screen.width() - 1);
    const int y = map(point.y, TouchMinY, TouchMaxY, 0, screen.height() - 1);
    if (x < ButtonX || x >= ButtonX + ButtonWidth || y < ButtonTop) return;
    const int offset = y - ButtonTop;
    const int index = offset / ButtonPitch;
    if (index >= AlertCount || offset % ButtonPitch >= ButtonHeight) return;

    selected = index;
    selectedAt = now;
    drawFrame();
    drawAnimation(0);
    playSound(alerts[selected]);
}
}  // namespace

void setup() {
    pinMode(Backlight, OUTPUT);
    digitalWrite(Backlight, HIGH);
    screen.init();
    screen.setRotation(1);
    touchBus.begin(TouchClock, TouchMiso, TouchMosi, TouchSelect);
    touch.begin(touchBus);
    touch.setRotation(1);
    initAudio();
#ifdef LCDWIKI_E32R28T
    pinMode(4, OUTPUT);
    digitalWrite(4, LOW);  // Enable the speaker amplifier.
    const int ledPins[] = {22, 16, 17};
#else
    const int ledPins[] = {4, 16, 17};
#endif
    for (int channel = 0; channel < 3; ++channel) {
        ledcSetup(channel, 5000, 8);
        ledcWrite(channel, 255);
        ledcAttachPin(ledPins[channel], channel);
    }
    selectedAt = millis();
    drawFrame();
    drawAnimation(0);
}

void loop() {
    feedAudio();
    const uint32_t now = millis();
    checkTouch(now);
    if (now - lastFrameAt >= 75) {
        lastFrameAt = now;
        drawAnimation(now - selectedAt);
    }
    delay(1);
}
