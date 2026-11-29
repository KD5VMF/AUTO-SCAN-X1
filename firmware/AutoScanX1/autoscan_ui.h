#pragma once

#include <Arduino.h>
#include <lvgl.h>
#include <math.h>
#include <driver/twai.h>
#include <Preferences.h>
#include <FS.h>
#include <SD.h>
#include <SPI.h>
#include <esp_io_expander.hpp>

// Enable only after checking physical CAN wiring,
// termination, and transceiver configuration.
#define ALLOW_VEHICLE_CAN 1

namespace AutoScan {

static const uint32_t BG     = 0x08111C;
static const uint32_t PANEL  = 0x142436;
static const uint32_t CYAN   = 0x42CEFF;
static const uint32_t GREEN  = 0x42E6A0;
static const uint32_t AMBER  = 0xFFBD59;
static const uint32_t RED    = 0xFF6464;
static const uint32_t WHITE  = 0xF2F7FF;
static const uint32_t MUTED  = 0x8BA4BC;

struct Sensor {
    const char *name;
    const char *unit;
    uint8_t pid;
    float value;
    uint32_t updated;
    bool valid;
};

static Sensor sensors[] = {
    {"Engine RPM",       "RPM",  0x0C,  850, 0, false},
    {"Vehicle speed",    "MPH",  0x0D,    0, 0, false},
    {"Coolant",          "F",    0x05,  194, 0, false},
    {"ECU voltage",      "V",    0x42, 14.2, 0, false},
    {"Engine load",      "%",    0x04,   24, 0, false},
    {"Throttle",         "%",    0x11,   18, 0, false},
    {"Intake air",       "F",    0x0F,   82, 0, false},
    {"Oil temperature",  "F",    0x5C,  201, 0, false},
    {"Fuel level",       "%",    0x2F,   76, 0, false},
    {"Short fuel trim",  "%",    0x06,  2.4, 0, false},
    {"Long fuel trim",   "%",    0x07, -1.6, 0, false},
    {"Airflow",          "g/s",  0x10,  6.2, 0, false},
    {"Manifold pressure","kPa",  0x0B,   38, 0, false},
    {"Fuel pressure",    "kPa",  0x0A,  340, 0, false},
    {"Timing advance",   "deg",  0x0E,   12, 0, false},
    {"Engine runtime",   "sec",  0x1F, 1240, 0, false},
    {"Barometric press.","kPa",  0x33,  101, 0, false},
    {"Fuel rate",        "L/h",  0x5E,  2.1, 0, false}
};

static const int SENSOR_COUNT =
    sizeof(sensors) / sizeof(sensors[0]);

static const char *pages[] = {
    "DIGITAL DASHBOARD",
    "ANALOG GAUGES",
    "ENGINE DATA",
    "FUEL SYSTEM",
    "TEMPERATURES",
    "ELECTRICAL",
    "TROUBLE CODES",
    "FREEZE FRAME",
    "EMISSIONS",
    "LIVE GRAPHS",
    "CAN ANALYZER",
    "DATA RECORDER",
    "VEHICLE INFO",
    "SETTINGS",
    "SYSTEM INFO"
};

static const uint32_t pageColors[] = {
    CYAN, GREEN, CYAN, AMBER, RED,
    CYAN, RED, AMBER, GREEN, CYAN,
    CYAN, GREEN, AMBER, MUTED, CYAN
};

static lv_obj_t *root = nullptr;
static lv_obj_t *values[24] = {};
static int valueIds[24] = {};
static int valueCount = 0;

static lv_obj_t *statusLabel = nullptr;
static lv_obj_t *rpmArc = nullptr;
static lv_obj_t *speedArc = nullptr;
static lv_obj_t *rpmText = nullptr;
static lv_obj_t *speedText = nullptr;

static lv_obj_t *chart = nullptr;
static lv_chart_series_t *rpmSeries = nullptr;
static lv_chart_series_t *speedSeries = nullptr;

static lv_obj_t *canText = nullptr;
static lv_obj_t *systemText = nullptr;

static constexpr bool demo = false;
static bool canStarted = false;
static bool metric = false;
static int currentPage = -1;

static uint32_t rxFrames = 0;
static uint32_t txFrames = 0;
static uint32_t busErrors = 0;
static uint32_t lastRequest = 0;
static uint32_t lastReply = 0;
static uint32_t ecuId = 0;
static int pending = -1;
static int nextSensor = 0;
static char lastFrame[100] = "No CAN frames received";

static void showPage(int page);

static lv_color_t color(uint32_t c) {
    return lv_color_hex(c);
}

static lv_obj_t *label(
    lv_obj_t *parent,
    const char *text,
    int x, int y,
    uint32_t c = WHITE,
    bool large = false
) {
    lv_obj_t *l = lv_label_create(parent);
    lv_label_set_text(l, text);
    lv_obj_set_pos(l, x, y);
    lv_obj_set_style_text_color(l, color(c), 0);
    lv_obj_set_style_text_font(
        l,
        large ? &lv_font_montserrat_30 :
                &lv_font_montserrat_16,
        0
    );
    return l;
}

static lv_obj_t *panel(
    int x, int y, int w, int h,
    uint32_t c = PANEL
) {
    lv_obj_t *p = lv_obj_create(root);
    lv_obj_set_pos(p, x, y);
    lv_obj_set_size(p, w, h);
    lv_obj_set_style_bg_color(p, color(c), 0);
    lv_obj_set_style_bg_opa(p, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(p, 1, 0);
    lv_obj_set_style_border_color(p, color(0x2C4358), 0);
    lv_obj_set_style_radius(p, 9, 0);
    lv_obj_set_style_pad_all(p, 0, 0);
    lv_obj_clear_flag(p, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    return p;
}

static void navigate(lv_event_t *e) {
    int page = (int)(intptr_t)lv_event_get_user_data(e);
    showPage(page);
}

static lv_obj_t *button(
    const char *text,
    int x, int y, int w, int h,
    uint32_t c,
    lv_event_cb_t callback,
    intptr_t data
) {
    lv_obj_t *b = lv_btn_create(root);
    lv_obj_set_pos(b, x, y);
    lv_obj_set_size(b, w, h);
    lv_obj_set_style_bg_color(b, color(c), 0);
    lv_obj_set_style_radius(b, 8, 0);
    lv_obj_set_style_shadow_width(b, 0, 0);

    lv_obj_t *l = lv_label_create(b);
    lv_label_set_text(l, text);
    lv_obj_set_style_text_color(l, color(WHITE), 0);
    lv_obj_set_style_text_font(l, &lv_font_montserrat_16, 0);
    lv_obj_center(l); lv_obj_clear_flag(l, LV_OBJ_FLAG_CLICKABLE);

    lv_obj_add_event_cb(
        b, callback, LV_EVENT_CLICKED,
        (void *)data
    );
    return b;
}

static bool fresh(int id) {
    return demo ||
        (sensors[id].valid &&
         millis() - sensors[id].updated < 12000);
}

static float displayValue(int id) {
    float v = sensors[id].value;

    if (metric && id == 1) {
        return v * 1.609344f;
    }

    if (metric && (id == 2 || id == 6 || id == 7)) {
        return (v - 32.0f) * 5.0f / 9.0f;
    }

    return v;
}

static const char *displayUnit(int id) {
    if (metric && id == 1) return "km/h";

    if (metric && (id == 2 || id == 6 || id == 7))
        return "C";

    return sensors[id].unit;
}

static void sensorCard(
    int id, int x, int y, int w, int h,
    uint32_t c = CYAN
) {
    lv_obj_t *p = panel(x, y, w, h);

    label(p, sensors[id].name, 12, 8, MUTED);

    lv_obj_t *v = label(p, "--", 12, 30, c, true);

    if (valueCount < 24) {
        values[valueCount] = v;
        valueIds[valueCount] = id;
        valueCount++;
    }
}

static void cardGrid(const int *ids, int count) {
    for (int i = 0; i < count; i++) {
        int col = i % 3;
        int row = i / 3;

        sensorCard(
            ids[i],
            12 + col * 260,
            70 + row * 115,
            252, 105,
            pageColors[currentPage]
        );
    }
}

static void message(
    const char *heading,
    const char *body,
    uint32_t c = CYAN
) {
    lv_obj_t *p = panel(12, 70, 776, 342);

    label(p, heading, 18, 16, c, true);

    lv_obj_t *l = label(p, body, 18, 70, WHITE);
    lv_obj_set_width(l, 738);
    lv_label_set_long_mode(l, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_line_space(l, 12, 0);
}

static void decodeSensor(int index, const uint8_t *d, int n);

static lv_obj_t *detailText = nullptr;
static Preferences prefs;

static esp_expander::CH422G *ioExpander = nullptr;

static bool sdMounted = false;
static bool recording = false;
static File logFile;
static uint32_t lastLog = 0;
static uint32_t recordedRows = 0;

static bool extendedCAN = false;
static bool listenOnly = false;
static bool requestActive = false;

static int canRate = 500;
static int protocolChoice = 0;
static int discoveryStage = 0;
static int discoveryMisses = 0;

static bool pidKnown[256] = {};
static bool pidSupported[256] = {};

static uint8_t requestMode = 0;
static uint8_t requestPID = 0;
static uint8_t requestFrame = 0;
static int requestSensor = -1;

static uint8_t isoBuffer[512] = {};
static uint16_t isoTotal = 0;
static uint16_t isoUsed = 0;
static uint8_t isoSequence = 1;
static uint32_t isoSender = 0;
static bool isoActive = false;

static uint32_t requestDeadline = 0;
static uint32_t lastSpecial = 0;
static uint32_t connectedAt = 0;
static uint32_t responseCount = 0;

static bool gotReadiness = false;
static uint8_t readiness[4] = {};

static String vin = "";
static String dtcStored = "Not requested";
static String dtcPending = "Not requested";
static String dtcPermanent = "Not requested";
static String freezeReport = "Not requested";
static String monitorReport = "Not requested";
static String connectionMessage = "Not connected";
static String sdMessage = "SD card not mounted";

static uint8_t specialStep = 0;
static uint8_t freezeStep = 0;
static int lastDiagnosticPage = -99;

static float freezeValues[5] = {};
static bool freezeValid[5] = {};
static const uint8_t freezePIDs[] = {
    0x0C, 0x0D, 0x05, 0x04, 0x06
};

static const char *protocolName() {
    switch (protocolChoice) {
        case 1: return "11-bit / 500 kbps";
        case 2: return "29-bit / 500 kbps";
        case 3: return "11-bit / 250 kbps";
        case 4: return "29-bit / 250 kbps";
        default: return "AUTO (passive detection)";
    }
}

static void resetValues() {
    for (int i = 0; i < SENSOR_COUNT; i++) {
        sensors[i].valid = false;
        sensors[i].updated = 0;
        sensors[i].value = 0;
    }

    memset(pidKnown, 0, sizeof(pidKnown));
    memset(pidSupported, 0, sizeof(pidSupported));
    memset(freezeValid, 0, sizeof(freezeValid));

    gotReadiness = false;
    vin = "";
    dtcStored = "Not requested";
    dtcPending = "Not requested";
    dtcPermanent = "Not requested";
    freezeReport = "Not requested";
    monitorReport = "Not requested";
}

static void stopRecording() {
    if (logFile) {
        logFile.flush();
        logFile.close();
    }
    if (recording) sdMessage = "Recording stopped";
    recording = false;
}

static void stopCan() {
    if (canStarted) {
        twai_stop();
        twai_driver_uninstall();
    }

    canStarted = false;
    requestActive = false;
    isoActive = false;
    listenOnly = false;
    pending = -1;
    ecuId = 0;
    lastReply = 0;
    resetValues();
    stopRecording();
    connectionMessage = "Disconnected";
}

static bool installCan(
    int rate,
    bool passive
) {
    if (canStarted) {
        twai_stop();
        twai_driver_uninstall();
        canStarted = false;
    }

    twai_general_config_t g =
        TWAI_GENERAL_CONFIG_DEFAULT(
            GPIO_NUM_15,
            GPIO_NUM_16,
            passive ? TWAI_MODE_LISTEN_ONLY :
                      TWAI_MODE_NORMAL
        );

    g.tx_queue_len = 1;
    g.rx_queue_len = 128;

    twai_timing_config_t t500 =
        TWAI_TIMING_CONFIG_500KBITS();

    twai_timing_config_t t250 =
        TWAI_TIMING_CONFIG_250KBITS();

    twai_timing_config_t t =
        rate == 250 ? t250 : t500;

    twai_filter_config_t f =
        TWAI_FILTER_CONFIG_ACCEPT_ALL();

    if (twai_driver_install(&g, &t, &f) != ESP_OK) {
        connectionMessage = "CAN driver installation failed";
        return false;
    }

    if (twai_start() != ESP_OK) {
        twai_driver_uninstall();
        connectionMessage = "CAN driver start failed";
        return false;
    }

    canStarted = true;
    listenOnly = passive;
    canRate = rate;
    requestActive = false;
    isoActive = false;
    connectedAt = millis();
    discoveryStage = 0;
    discoveryMisses = 0;
    lastRequest = millis();

    return true;
}

static bool startCan() {
    stopCan();

    rxFrames = 0;
    txFrames = 0;
    responseCount = 0;
    busErrors = 0;
    nextSensor = 0;
    specialStep = 0;
    freezeStep = 0;

    if (protocolChoice == 0) {
        extendedCAN = false;
        connectionMessage = "Listening at 500 kbps";
        return installCan(500, true);
    }

    extendedCAN =
        protocolChoice == 2 ||
        protocolChoice == 4;

    int rate =
        protocolChoice >= 3 ? 250 : 500;

    connectionMessage = "Searching for OBD-II ECU";

    return installCan(rate, false);
}

static void setExpander(
    esp_expander::CH422G *expander
) {
    ioExpander = expander;
}

static bool mountSD() {
    if (sdMounted) return true;

    if (!ioExpander) {
        sdMessage = "I/O expander unavailable";
        return false;
    }

    ioExpander->pinMode(4, OUTPUT);
    ioExpander->digitalWrite(4, LOW);

    SPI.setHwCs(false);
    SPI.begin(12, 13, 11, -1);

    if (!SD.begin(-1, SPI, 4000000)) {
        sdMessage = "SD card mount failed";
        return false;
    }

    if (SD.cardType() == CARD_NONE) {
        sdMessage = "No SD card installed";
        return false;
    }

    sdMounted = true;
    sdMessage = "SD card mounted";
    return true;
}

static void recordEvent(lv_event_t *e) {
    if (recording) {
        stopRecording();
        sdMessage = "Recording stopped";
    } else {
        if (!ecuId || !canStarted || millis() - lastReply > 3000) {
            sdMessage = "Connect to ECU before recording";
        } else if (mountSD()) {
            char filename[32];

            for (int i = 1; i < 10000; i++) {
                snprintf(
                    filename, sizeof(filename),
                    "/X1-%04d.csv", i
                );

                if (!SD.exists(filename)) {
                    logFile =
                        SD.open(filename, FILE_WRITE);
                    break;
                }
            }

            if (logFile) {
                logFile.print("uptime_ms");

                for (int i = 0; i < SENSOR_COUNT; i++) {
                    logFile.print(",");
                    logFile.print(sensors[i].name);
                    logFile.print("_");
                    logFile.print(sensors[i].unit);
                }

                logFile.println();
                logFile.flush();

                recording = true;
                recordedRows = 0;
                sdMessage = String("Recording: ") + filename;
            } else {
                sdMessage = "Cannot create CSV file";
            }
        }
    }

    showPage(11);
}

static void protocolEvent(lv_event_t *e) {
    stopCan();
    protocolChoice = (protocolChoice + 1) % 5;
    prefs.putInt("protocol", protocolChoice);
    showPage(13);
}

static uint32_t physicalRequestID(uint32_t responder) {
    if (!extendedCAN) return responder - 8;

    return 0x18DA00F1UL |
        ((responder & 0xFFUL) << 8);
}

static bool validResponder(
    const twai_message_t &m
) {
    if (m.rtr || m.data_length_code > 8)
        return false;

    if (extendedCAN) {
        return m.extd &&
            (m.identifier & 0x1FFFFF00UL)
                == 0x18DAF100UL;
    }

    return !m.extd &&
        m.identifier >= 0x7E8 &&
        m.identifier <= 0x7EF;
}

static bool sendCAN(
    uint32_t id,
    const uint8_t *bytes
) {
    if (!canStarted || listenOnly)
        return false;

    twai_message_t m = {};

    m.identifier = id;
    m.extd = extendedCAN;
    m.ss = 1;
    m.data_length_code = 8;

    memcpy(m.data, bytes, 8);

    if (twai_transmit(&m, 0) != ESP_OK)
        return false;

    txFrames++;
    return true;
}

static bool sendOBD(
    uint8_t mode,
    uint8_t pid,
    int sensor = -1,
    uint8_t frame = 0
) {
    if (requestActive || listenOnly)
        return false;

    uint8_t b[8] = {};

    b[0] = 1;
    b[1] = mode;

    if (mode == 0x01 ||
        mode == 0x02 ||
        mode == 0x09) {

        b[0] = 2;
        b[2] = pid;
    }

    if (mode == 0x02) {
        b[0] = 3;
        b[3] = frame;
    }

    uint32_t id = ecuId ?
        physicalRequestID(ecuId) :
        extendedCAN ? 0x18DB33F1UL : 0x7DF;

    if (!sendCAN(id, b)) return false;

    requestMode = mode;
    requestPID = pid;
    requestSensor = sensor;
    requestFrame = frame;
    requestActive = true;
    requestDeadline = millis() + 1200;
    lastRequest = millis();
    isoActive = false;

    return true;
}

static String dtcDescription(
    const String &c
) {
    if (c == "P0100") return "MAF circuit";
    if (c == "P0101") return "MAF range/performance";
    if (c == "P0113") return "Intake air sensor high";
    if (c == "P0128") return "Coolant below thermostat temp";
    if (c == "P0130") return "Oxygen sensor circuit";
    if (c == "P0135") return "O2 sensor heater circuit";
    if (c == "P0171") return "System too lean bank 1";
    if (c == "P0172") return "System too rich bank 1";
    if (c == "P0174") return "System too lean bank 2";
    if (c == "P0175") return "System too rich bank 2";
    if (c == "P0300") return "Random/multiple misfire";
    if (c == "P0301") return "Cylinder 1 misfire";
    if (c == "P0302") return "Cylinder 2 misfire";
    if (c == "P0303") return "Cylinder 3 misfire";
    if (c == "P0304") return "Cylinder 4 misfire";
    if (c == "P0305") return "Cylinder 5 misfire";
    if (c == "P0306") return "Cylinder 6 misfire";
    if (c == "P0401") return "EGR flow insufficient";
    if (c == "P0420") return "Catalyst efficiency bank 1";
    if (c == "P0430") return "Catalyst efficiency bank 2";
    if (c == "P0440") return "EVAP system fault";
    if (c == "P0442") return "EVAP small leak";
    if (c == "P0455") return "EVAP gross leak";
    if (c == "P0456") return "EVAP very small leak";
    if (c == "P0500") return "Vehicle speed sensor";
    if (c == "P0562") return "System voltage low";
    if (c == "P0700") return "Transmission control fault";

    return "Refer to vehicle service data";
}

static String decodeDTC(uint8_t a, uint8_t b) {
    const char *family = "PCBU";
    char code[8];

    snprintf(
        code, sizeof(code),
        "%c%u%X%02X",
        family[a >> 6],
        (a >> 4) & 3,
        a & 15,
        b
    );

    return String(code);
}

static String parseDTC(
    const uint8_t *p,
    int n
) {
    if (n < 2) return "Malformed response";

    unsigned count = p[1];

    if (count > (unsigned)(n - 2) / 2)
        return "Incomplete ECU response";

    if (count == 0)
        return "No codes reported";

    String result;

    for (unsigned i = 0; i < count; i++) {

        uint8_t a = p[2 + i * 2];
        uint8_t b = p[3 + i * 2];

        String c = decodeDTC(a, b);

        result += c;
        result += " - ";
        result += dtcDescription(c);
        result += "\n";
    }

    return result;
}

static void recordSupported(
    uint8_t base,
    const uint8_t *p
) {
    for (int i = 0; i < 32; i++) {
        int pid = base + i + 1;

        if (pid >= 256) break;

        pidKnown[pid] = true;
        pidSupported[pid] =
            (p[i / 8] &
            (0x80 >> (i % 8))) != 0;
    }
}

static void handlePayload(
    uint32_t sender,
    const uint8_t *p,
    int n
) {
    if (!requestActive || n < 1)
        return;

    if (ecuId && sender != ecuId)
        return;

    if (n >= 3 &&
        p[0] == 0x7F &&
        p[1] == requestMode) {

        if (p[2] == 0x78) {
            requestDeadline = millis() + 1200;
            return;
        }

        requestActive = false;
        isoActive = false;
        return;
    }

    if (p[0] != requestMode + 0x40)
        return;

    if (requestMode == 0x01 ||
        requestMode == 0x02 ||
        requestMode == 0x09) {
        if (n < 2 || p[1] != requestPID) return;
    }
    if (requestMode == 0x01 && (requestPID == 0 || requestPID == 0x20 || requestPID == 0x40 || requestPID == 0x60 || requestPID == 1) && n < 6) return;

    if (requestMode == 0x02 &&
        (n < 3 || p[2] != requestFrame))
        return;

    if (!ecuId) ecuId = sender;

    lastReply = millis();
    responseCount++;
    connectionMessage = "ECU responding";

    if (requestMode == 0x01) {

        if (requestPID == 0x00 ||
            requestPID == 0x20 ||
            requestPID == 0x40 ||
            requestPID == 0x60) {

            if (n >= 6)
                recordSupported(requestPID, p + 2);
        }

        if (requestPID == 0x01 && n >= 6) {
            memcpy(readiness, p + 2, 4);
            gotReadiness = true;
        }

        if (requestSensor >= 0 &&
            requestSensor < SENSOR_COUNT &&
            n >= 3) {

            decodeSensor(
                requestSensor,
                p + 2,
                n - 2
            );
        }

    } else if (requestMode == 0x03) {

        dtcStored = parseDTC(p, n);

    } else if (requestMode == 0x07) {

        dtcPending = parseDTC(p, n);

    } else if (requestMode == 0x0A) {

        dtcPermanent = parseDTC(p, n);

    } else if (requestMode == 0x09 &&
               requestPID == 0x02) {

        if (n >= 20 && p[2] == 1) {

            String candidate;

            for (int i = 3; i < 20; i++) {
                char c = (char)p[i];

                if ((c >= '0' && c <= '9') ||
                    (c >= 'A' && c <= 'Z' &&
                     c != 'I' && c != 'O' &&
                     c != 'Q')) {

                    candidate += c;
                }
            }

            if (candidate.length() == 17)
                vin = candidate;
        }

    } else if (requestMode == 0x02) {

        int a = n >= 4 ? p[3] : 0;
        int b = n >= 5 ? p[4] : 0;

        if (requestPID == 0x0C && n >= 5) {
            freezeValues[0] = (a * 256 + b) / 4.0f;
            freezeValid[0] = true;
        }

        if (requestPID == 0x0D && n >= 4) {
            freezeValues[1] = a * 0.621371f;
            freezeValid[1] = true;
        }

        if (requestPID == 0x05 && n >= 4) {
            freezeValues[2] = (a - 40) * 1.8f + 32;
            freezeValid[2] = true;
        }

        if (requestPID == 0x04 && n >= 4) {
            freezeValues[3] = a * 100.0f / 255.0f;
            freezeValid[3] = true;
        }

        if (requestPID == 0x06 && n >= 4) {
            freezeValues[4] = (a - 128) * 100.0f / 128.0f;
            freezeValid[4] = true;
        }

        if (requestPID == 0x02 && n >= 5) {
            freezeReport =
                (a || b) ?
                decodeDTC(a, b) :
                String("No triggering DTC reported");
        }

    } else if (requestMode == 0x06) {

        monitorReport = "Mode 06 raw ECU response:\n";

        for (int i = 1; i < n && i < 64; i++) {
            char hex[5];
            snprintf(hex, sizeof(hex), "%02X ", p[i]);
            monitorReport += hex;
        }
    }

    requestActive = false;
    isoActive = false;
}

static void receiveISO(
    const twai_message_t &m
) {
    if (!requestActive ||
        !validResponder(m) ||
        m.data_length_code < 2)
        return;

    if (ecuId && m.identifier != ecuId)
        return;

    const uint8_t *d = m.data;
    int dlc = m.data_length_code;
    int type = d[0] >> 4;

    if (type == 0) {

        int length = d[0] & 15;

        if (length > 0 &&
            length <= 7 &&
            length <= dlc - 1) {

            handlePayload(
                m.identifier,
                d + 1,
                length
            );
        }

    } else if (type == 1 && dlc == 8) {

        if (isoActive) return;

        int length =
            ((d[0] & 15) << 8) | d[1];

        if (length <= 7 ||
            length > sizeof(isoBuffer) ||
            d[2] != requestMode + 0x40)
            return;

        if ((requestMode == 0x01 ||
             requestMode == 0x02 ||
             requestMode == 0x09) &&
             d[3] != requestPID)
            return;

        isoTotal = length;
        isoUsed = dlc - 2;
        isoSender = m.identifier;
        isoSequence = 1;
        isoActive = true;

        memcpy(isoBuffer, d + 2, isoUsed);

        uint8_t flow[8] = {
            0x30, 0x00, 0x0A,
            0, 0, 0, 0, 0
        };

        if (!sendCAN(
            physicalRequestID(isoSender),
            flow
        )) {
            isoActive = false;
            requestActive = false;
        }

        requestDeadline = millis() + 1200;

    } else if (type == 2 && isoActive) {

        if (m.identifier != isoSender)
            return;

        if ((d[0] & 15) != isoSequence) {
            isoActive = false;
            requestActive = false;
            return;
        }

        isoSequence = (isoSequence + 1) & 15;

        int amount = dlc - 1;

        if (amount > isoTotal - isoUsed)
            amount = isoTotal - isoUsed;

        memcpy(
            isoBuffer + isoUsed,
            d + 1,
            amount
        );

        isoUsed += amount;
        requestDeadline = millis() + 1200;

        if (isoUsed >= isoTotal) {

            handlePayload(
                isoSender,
                isoBuffer,
                isoTotal
            );

            isoActive = false;
        }
    }
}

static String readinessText() {

    if (!gotReadiness)
        return "No readiness response received";

    String s;

    s += (readiness[0] & 0x80) ?
        "MIL: ON\n" : "MIL: OFF\n";

    s += "Confirmed DTC count: ";
    s += String(readiness[0] & 0x7F);
    s += "\n";

    const char *continuous[] = {
        "Misfire",
        "Fuel system",
        "Components"
    };

    for (int i = 0; i < 3; i++) {

        s += continuous[i];
        s += ": ";

        if (!(readiness[1] & (1 << i))) {
            s += "Unsupported\n";
        } else {
            s += readiness[1] & (1 << (i + 4)) ?
                "NOT READY\n" : "READY\n";
        }
    }

    const char *spark[] = {
        "Catalyst",
        "Heated catalyst",
        "EVAP",
        "Secondary air",
        "A/C refrigerant",
        "Oxygen sensor",
        "O2 heater",
        "EGR/VVT"
    };

    const char *diesel[] = {
        "NMHC catalyst",
        "NOx/SCR",
        "Reserved",
        "Boost pressure",
        "Reserved",
        "Exhaust gas sensor",
        "PM filter",
        "EGR/VVT"
    };

    bool compression = readiness[1] & 8;

    for (int i = 0; i < 8; i++) {

        if (!(readiness[2] & (1 << i)))
            continue;

        s += compression ? diesel[i] : spark[i];
        s += ": ";

        s += readiness[3] & (1 << i) ?
            "NOT READY\n" : "READY\n";
    }

    return s;
}

static void recordData() {
    if (!recording ||
        !logFile ||
        millis() - lastLog < 1000)
        return;

    lastLog = millis();

    logFile.print(millis());

    for (int i = 0; i < SENSOR_COUNT; i++) {

        logFile.print(",");

        if (sensors[i].valid &&
            millis() - sensors[i].updated < 12000) {

            logFile.print(sensors[i].value, 3);
        }
    }

    logFile.println();
    recordedRows++;

    if (recordedRows % 5 == 0)
        logFile.flush();
}

static void scheduleOBD() {

    if (requestActive ||
        millis() - lastRequest < 180)
        return;

    if (!ecuId) {

        if (discoveryMisses >= 3) {

            if (protocolChoice == 0 &&
                !extendedCAN) {

                extendedCAN = true;
                discoveryMisses = 0;

            } else {

                stopCan();
                connectionMessage =
                    "No OBD-II response. Check connection.";
                return;
            }
        }

        if (sendOBD(0x01, 0x00))
            discoveryMisses++;

        return;
    }

    if (discoveryStage < 3) {

        uint8_t base =
            0x20 * (discoveryStage + 1);

        discoveryStage++;

        if (pidSupported[base]) {
            sendOBD(0x01, base);
            return;
        }
    }

    if (currentPage != lastDiagnosticPage) {

        lastDiagnosticPage = currentPage;
        specialStep = 0;
        freezeStep = 0;
        lastSpecial = 0;
    }

    if (currentPage == 6 &&
        specialStep < 3) {

        const uint8_t modes[] = {
            0x03, 0x07, 0x0A
        };

        if (sendOBD(modes[specialStep], 0))
            specialStep++;

        return;
    }

    if (currentPage == 7 &&
        freezeStep < 6) {

        uint8_t pid = freezeStep == 0 ?
            0x02 : freezePIDs[freezeStep - 1];

        if (sendOBD(0x02, pid, -1, 0))
            freezeStep++;

        return;
    }

    if (currentPage == 8 &&
        millis() - lastSpecial > 5000) {

        if (sendOBD(0x01, 0x01)) {
            lastSpecial = millis();
            return;
        }
    }

    if (currentPage == 12 &&
        vin.length() == 0 &&
        specialStep < 2) {

        if (sendOBD(0x09, 0x02))
            specialStep++;

        return;
    }

    for (int i = 0; i < SENSOR_COUNT; i++) {

        int index = nextSensor;
        nextSensor =
            (nextSensor + 1) % SENSOR_COUNT;

        uint8_t pid = sensors[index].pid;

        if (!pidKnown[pid] ||
            !pidSupported[pid])
            continue;

        sendOBD(0x01, pid, index);
        return;
    }

    if (millis() - lastRequest > 1500)
        sendOBD(0x01, 0x00);
}

static void refreshDetail() {

    if (!detailText) return;

    String s;

    switch (currentPage) {

        case 6:
            s = "STORED CODES - MODE 03\n";
            s += dtcStored;
            s += "\nPENDING CODES - MODE 07\n";
            s += dtcPending;
            s += "\nPERMANENT CODES - MODE 0A\n";
            s += dtcPermanent;
            break;

        case 7:

            s = "Triggering code: ";
            s += freezeReport;
            s += "\nFrame number: 0\n";

            for (int i = 0; i < 5; i++) {

                const char *names[] = {
                    "RPM",
                    "Speed MPH",
                    "Coolant F",
                    "Engine load %",
                    "Short fuel trim %"
                };

                s += names[i];
                s += ": ";

                if (freezeValid[i])
                    s += String(freezeValues[i], 1);
                else
                    s += "--";

                s += "\n";
            }
            break;

        case 8:
            s = readinessText();
            break;

        case 11:

            s = sdMessage;
            s += "\nRows recorded: ";
            s += String(recordedRows);
            s += "\nRecording interval: 1 second";
            s += "\nMissing or stale readings are blank.";
            s += "\nStop recording before removing SD.";
            break;

        case 12: {

            s = "VIN: ";
            s += vin.length() ? vin : "--";
            s += "\nConnection: ";
            s += connectionMessage;
            s += "\nCAN rate: ";
            s += String(canRate);
            s += " kbps";
            s += extendedCAN ?
                "\nIdentifier: 29-bit" :
                "\nIdentifier: 11-bit";

            s += "\nECU address: 0x";
            s += String(ecuId, HEX);

            int supported = 0;

            for (int i = 0; i < 256; i++)
                if (pidSupported[i]) supported++;

            s += "\nSupported PIDs discovered: ";
            s += String(supported);
            s += "\nValid responses: ";
            s += String(responseCount);
            break;
        }

        default:
            return;
    }

    if (strcmp(lv_label_get_text(detailText), s.c_str()) != 0)
        lv_label_set_text(detailText, s.c_str());
}

static void modeEvent(lv_event_t *e) {
    stopCan();
    showPage(13);
}
static void unitEvent(lv_event_t *e) {
    metric = !metric; prefs.putBool("metric", metric);
    showPage(13);
}

static void connectEvent(lv_event_t *e) {
    startCan();
    showPage(13);
}

static void decodeSensor(
    int index,
    const uint8_t *d,
    int n
) {
    if (n < 1) return;

    Sensor &s = sensors[index];

    int a = d[0];
    int b = n >= 2 ? d[1] : 0;
    int ab = a * 256 + b;

    float v = 0;

    switch (s.pid) {

        case 0x0C:
            if (n < 2) return;
            v = ab / 4.0f;
            break;

        case 0x0D:
            v = a * 0.621371f;
            break;

        case 0x05:
        case 0x0F:
        case 0x5C:
            v = (a - 40) * 1.8f + 32;
            break;

        case 0x42:
            if (n < 2) return;
            v = ab / 1000.0f;
            break;

        case 0x04:
        case 0x11:
        case 0x2F:
            v = a * 100.0f / 255.0f;
            break;

        case 0x06:
        case 0x07:
            v = (a - 128) * 100.0f / 128.0f;
            break;

        case 0x10:
            if (n < 2) return;
            v = ab / 100.0f;
            break;

        case 0x0B:
        case 0x33:
            v = a;
            break;

        case 0x0A:
            v = a * 3.0f;
            break;

        case 0x0E:
            v = a / 2.0f - 64;
            break;

        case 0x1F:
            if (n < 2) return;
            v = ab;
            break;

        case 0x5E:
            if (n < 2) return;
            v = ab * 0.05f;
            break;

        default:
            return;
    }

    s.value = v;
    s.updated = millis();
    s.valid = true;
}


static void pollCan() {

    if (!canStarted) return;

    twai_status_info_t info = {};

    if (twai_get_status_info(&info) == ESP_OK) {

        busErrors = info.bus_error_count;

        if (!listenOnly &&
            (info.state == TWAI_STATE_BUS_OFF ||
             info.tx_error_counter >= 32)) {

            stopCan();
            connectionMessage =
                "CAN fault - disconnected";
            return;
        }
    }

    twai_message_t m = {};

    int received = 0;

    for (int i = 0; i < 96; i++) {

        if (twai_receive(&m, 0) != ESP_OK)
            break;

        if (m.data_length_code > 8)
            continue;

        rxFrames++;
        received++;

        snprintf(
            lastFrame, sizeof(lastFrame),
            "%08lX DLC:%u",
            (unsigned long)m.identifier,
            m.data_length_code
        );

        for (int j = 0;
             j < m.data_length_code;
             j++) {

            size_t used = strlen(lastFrame);

            snprintf(
                lastFrame + used,
                sizeof(lastFrame) - used,
                " %02X", m.data[j]
            );
        }

        if (!listenOnly)
            receiveISO(m);
    }

    if (listenOnly) {

        if (received >= 1 && rxFrames >= 10) {

            int rate = canRate;

            if (installCan(rate, false)) {
                connectionMessage =
                    "CAN speed detected. Searching ECU.";
            }

        } else if (millis() - connectedAt > 1800) {

            if (canRate == 500) {
                rxFrames = 0;
                installCan(250, true);
                connectionMessage =
                    "Listening at 250 kbps";
            } else {
                stopCan();
                connectionMessage =
                    "No CAN traffic. Select protocol manually.";
            }
        }

        return;
    }

    if (requestActive &&
        (int32_t)(millis() - requestDeadline) >= 0) {

        requestActive = false;
        isoActive = false;

        if (requestMode == 0x03)
            dtcStored = "No response";

        if (requestMode == 0x07)
            dtcPending = "No response";

        if (requestMode == 0x0A)
            dtcPermanent = "No response";
    }

    if (ecuId &&
        millis() - lastReply > 15000) {

        stopCan();
        connectionMessage =
            "ECU communication lost";
        return;
    }

    scheduleOBD();
    recordData();
}
static void createGauge(
    int x, int maximum,
    const char *name,
    uint32_t c,
    lv_obj_t **arcOut,
    lv_obj_t **textOut
) {
    lv_obj_t *arc = lv_arc_create(root);

    lv_obj_set_size(arc, 240, 240);
    lv_obj_set_pos(arc, x, 75);

    lv_arc_set_rotation(arc, 135);
    lv_arc_set_bg_angles(arc, 0, 270);
    lv_arc_set_range(arc, 0, maximum);
    lv_arc_set_value(arc, 0);

    lv_obj_set_style_arc_color(
        arc, color(0x273B50), LV_PART_MAIN
    );

    lv_obj_set_style_arc_color(
        arc, color(c), LV_PART_INDICATOR
    );

    lv_obj_set_style_arc_width(
        arc, 16, LV_PART_MAIN
    );

    lv_obj_set_style_arc_width(
        arc, 16, LV_PART_INDICATOR
    );

    lv_obj_remove_style(
        arc, nullptr, LV_PART_KNOB
    );

    lv_obj_clear_flag(
        arc, LV_OBJ_FLAG_CLICKABLE
    );

    lv_obj_t *value =
        label(root, "--", x, 0, c, true);

    lv_obj_set_width(value, 240);

    lv_obj_set_style_text_align(
        value, LV_TEXT_ALIGN_CENTER, 0
    );

    lv_obj_set_y(value, 177);

    lv_obj_t *caption =
        label(root, name, x, 217, MUTED);

    lv_obj_set_width(caption, 240);

    lv_obj_set_style_text_align(
        caption, LV_TEXT_ALIGN_CENTER, 0
    );

    *arcOut = arc;
    *textOut = value;
}


static void detailWindow(
    const char *heading,
    uint32_t accent
) {
    lv_obj_t *p = panel(12, 70, 776, 342);

    label(p, heading, 14, 10, accent, true);

    lv_obj_t *area = lv_obj_create(p);

    lv_obj_set_pos(area, 10, 55);
    lv_obj_set_size(area, 752, 275);

    lv_obj_set_style_bg_opa(
        area, LV_OPA_TRANSP, 0
    );

    lv_obj_set_style_border_width(area, 0, 0);
    lv_obj_set_style_pad_all(area, 4, 0);

    lv_obj_set_scroll_dir(area, LV_DIR_VER);

    detailText = lv_label_create(area);

    lv_obj_set_width(detailText, 728);

    lv_label_set_long_mode(
        detailText, LV_LABEL_LONG_WRAP
    );

    lv_obj_set_style_text_font(
        detailText, &lv_font_montserrat_16, 0
    );

    lv_obj_set_style_text_color(
        detailText, color(WHITE), 0
    );

    lv_obj_set_style_text_line_space(
        detailText, 6, 0
    );

    refreshDetail();
}

static void showPage(int page) {

    currentPage = page; detailText = nullptr;

    valueCount = 0;
    rpmArc = nullptr;
    speedArc = nullptr;
    rpmText = nullptr;
    speedText = nullptr;
    chart = nullptr;
    rpmSeries = nullptr;
    speedSeries = nullptr;
    canText = nullptr;
    systemText = nullptr;

    lv_obj_clean(root);

    lv_obj_set_style_bg_color(root, color(BG), 0);
    lv_obj_clear_flag(root, LV_OBJ_FLAG_SCROLLABLE);

    panel(0, 0, 800, 58, 0x102033);

    if (page >= 0) {
        button(
            "HOME", 8, 8, 82, 42,
            0x28465F, navigate, -1
        );

        label(root, pages[page], 105, 18, CYAN);
    } else {
        label(
            root, "AUTO-SCAN X1",
            14, 10, CYAN, true
        );
    }

    statusLabel =
        label(root, "WAITING FOR ECU", 610, 19, AMBER);

    panel(0, 440, 800, 40, 0x102033);

    label(
        root, "X1  |  OBD-II DIAGNOSTICS",
        12, 11 + 440, MUTED
    );

    label(
        root, "V2.1  |  ESP32-S3",
        590, 451, MUTED
    );

    if (page < 0) {

        for (int i = 0; i < 15; i++) {

            int col = i % 3;
            int row = i / 3;

            lv_obj_t *b = button(
                pages[i],
                12 + col * 260,
                68 + row * 72,
                252, 64,
                PANEL,
                navigate, i
            );

            lv_obj_set_style_border_width(b, 2, 0);

            lv_obj_set_style_border_color(
                b, color(pageColors[i]), 0
            );
        }

        return;
    }

    switch (page) {

        case 0: {
            const int ids[] = {
                0, 1, 2, 3, 4, 5, 7, 8, 6
            };
            cardGrid(ids, 9);
            break;
        }

        case 1:
            createGauge(
                100, 8000, "ENGINE RPM",
                CYAN, &rpmArc, &rpmText
            );

            createGauge(
                460, metric ? 260 : 160,
                metric ? "KM/H" : "MPH",
                GREEN, &speedArc, &speedText
            );

            sensorCard(2, 12, 325, 252, 98, AMBER);
            sensorCard(3, 272, 325, 252, 98, GREEN);
            sensorCard(8, 532, 325, 252, 98, CYAN);
            break;

        case 2: {
            const int ids[] = {
                0, 4, 5, 11, 12, 14, 15, 16, 1
            };
            cardGrid(ids, 9);
            break;
        }

        case 3: {
            const int ids[] = {
                8, 9, 10, 13, 17, 11
            };
            cardGrid(ids, 6);
            break;
        }

        case 4: {
            const int ids[] = {2, 6, 7};
            cardGrid(ids, 3);

            label(
                root,
                "Temperatures are reported by the ECU.",
                20, 205, MUTED
            );
            break;
        }

        case 5:
            sensorCard(3, 12, 70, 776, 120, GREEN);

            label(
                root,
                "ECU control module supply voltage",
                24, 215, MUTED
            );

            label(
                root,
                "Voltage is not a battery health test.",
                24, 250, MUTED
            );
            break;

        case 6:
            detailWindow("DIAGNOSTIC TROUBLE CODES", RED);
            specialStep = 0;
            break;

        case 7:
            detailWindow("FREEZE FRAME DATA", AMBER);
            freezeStep = 0;
            break;

        case 8:
            detailWindow("EMISSIONS READINESS", GREEN);
            lastSpecial = 0;
            break;

        case 9:
            chart = lv_chart_create(root);
            lv_obj_set_pos(chart, 20, 72);
            lv_obj_set_size(chart, 760, 310);

            lv_obj_set_style_bg_color(
                chart, color(PANEL), 0
            );

            lv_chart_set_type(
                chart, LV_CHART_TYPE_LINE
            );

            lv_chart_set_point_count(chart, 90);

            lv_chart_set_range(
                chart, LV_CHART_AXIS_PRIMARY_Y,
                0, 100
            );

            lv_chart_set_update_mode(
                chart, LV_CHART_UPDATE_MODE_SHIFT
            );

            rpmSeries = lv_chart_add_series(
                chart, color(CYAN),
                LV_CHART_AXIS_PRIMARY_Y
            );

            speedSeries = lv_chart_add_series(
                chart, color(GREEN),
                LV_CHART_AXIS_PRIMARY_Y
            );

            label(
                root,
                "RPM / 80",
                35, 400, CYAN
            );

            label(
                root,
                "Speed: MPH",
                220, 400, GREEN
            );
            break;

        case 10:
            panel(12, 70, 776, 342);

            canText = label(
                root, "CAN interface disabled",
                28, 90, CYAN
            );

            lv_obj_set_width(canText, 730);
            lv_label_set_long_mode(
                canText, LV_LABEL_LONG_WRAP
            );

            lv_obj_set_style_text_line_space(
                canText, 12, 0
            );
            break;

        case 11:
            detailWindow("SD DATA RECORDER", GREEN);

            button(
                recording ? "STOP RECORDING" :
                            "START RECORDING",
                480, 365, 285, 48,
                recording ? 0x773333 : 0x235C4A,
                recordEvent, 0
            );
            break;

        case 12:
            detailWindow("VEHICLE IDENTIFICATION", CYAN);
            specialStep = 0;
            break;

        case 13:

            button(
                "CONNECT ECU",
                12, 75, 378, 65,
                0x235C4A, connectEvent, 0
            );

            button(
                "DISCONNECT",
                405, 75, 378, 65,
                0x773333, modeEvent, 0
            );

            button(
                protocolName(),
                12, 152, 771, 65,
                0x29465E, protocolEvent, 0
            );

            button(
                metric ? "UNITS: METRIC" :
                         "UNITS: US",
                12, 230, 378, 65,
                0x29465E, unitEvent, 0
            );

            button(
                "DATA RECORDER",
                405, 230, 378, 65,
                0x29465E, navigate, 11
            );

            label(
                root,
                "Read-only ECU diagnostics",
                20, 320, GREEN
            );

            label(
                root,
                "Tap protocol to select or use AUTO.",
                20, 350, MUTED
            );

            label(
                root,
                "Use only on a verified CAN interface.",
                20, 380, AMBER
            );
            break;

        case 14:
            panel(12, 70, 776, 342);

            systemText = label(
                root, "Reading system information...",
                28, 90, CYAN
            );

            lv_obj_set_style_text_line_space(
                systemText, 9, 0
            );
            break;
    }
}

static void update(lv_timer_t *timer) {

    
    

    const char *state =
        
        !canStarted ? "NOT CONNECTED" :
        lastReply && millis() - lastReply < 3000 ?
        "ECU ONLINE" : "WAITING FOR ECU";

    lv_label_set_text(statusLabel, state);

    lv_obj_set_style_text_color(
        statusLabel,
        color(demo ? AMBER :
              canStarted && lastReply &&
              millis() - lastReply < 3000 ?
              GREEN : RED),
        0
    );

    for (int i = 0; i < valueCount; i++) {

        int id = valueIds[i];

        if (!fresh(id)) {
            lv_label_set_text(values[i], "--");
            continue;
        }

        char buf[64];

        snprintf(
            buf, sizeof(buf),
            "%.1f %s",
            displayValue(id),
            displayUnit(id)
        );

        lv_label_set_text(values[i], buf);
    }

    if (rpmArc && speedArc) {

        lv_arc_set_value(
            rpmArc,
            fresh(0) ? (int)sensors[0].value : 0
        );

        lv_arc_set_value(
            speedArc,
            fresh(1) ? (int)displayValue(1) : 0
        );

        char buf[32];

        if (fresh(0)) {
            snprintf(
                buf, sizeof(buf), "%.0f",
                sensors[0].value
            );
            lv_label_set_text(rpmText, buf);
        } else {
            lv_label_set_text(rpmText, "--");
        }

        if (fresh(1)) {
            snprintf(
                buf, sizeof(buf), "%.0f",
                displayValue(1)
            );
            lv_label_set_text(speedText, buf);
        } else {
            lv_label_set_text(speedText, "--");
        }
    }

    if (chart) {

        int r = fresh(0) ?
            (int)(sensors[0].value / 80.0f) :
            LV_CHART_POINT_NONE;

        int s = fresh(1) ?
            (int)sensors[1].value :
            LV_CHART_POINT_NONE;

        lv_chart_set_next_value(
            chart, rpmSeries, r
        );

        lv_chart_set_next_value(
            chart, speedSeries, s
        );
    }

    if (canText) {
        char buf[350];

        snprintf(
            buf, sizeof(buf),
            "CAN controller: %s\n"
            "Target protocol: %s / %d kbps\n"
            "Receive frames: %lu\n"
            "Transmit requests: %lu\n"
            "Bus errors: %lu\n"
            "Selected ECU: 0x%03lX\n\n"
            "Last received frame:\n%s",
            canStarted ? (listenOnly ? "LISTENING" : "ACTIVE") : "DISABLED",
            extendedCAN ? "29-bit" : "11-bit",
            canRate,
            (unsigned long)rxFrames,
            (unsigned long)txFrames,
            (unsigned long)busErrors,
            (unsigned long)ecuId,
            lastFrame
        );

        lv_label_set_text(canText, buf);
    }

    refreshDetail(); if (systemText) {
        char buf[450];

        snprintf(
            buf, sizeof(buf),
            "AUTO-SCAN X1 V2.1\n"
            "Processor: ESP32-S3 / %u MHz\n"
            "Display: 800 x 480 IPS\n"
            "Flash size: %lu MB\n"
            "PSRAM size: %lu KB\n"
            "Free PSRAM: %lu KB\n"
            "Free internal heap: %lu KB\n"
            "LVGL: %d.%d.%d\n"
            "Uptime: %lu seconds",
            getCpuFrequencyMhz(),
            (unsigned long)(ESP.getFlashChipSize() /
                            1048576),
            (unsigned long)(ESP.getPsramSize() / 1024),
            (unsigned long)(ESP.getFreePsram() / 1024),
            (unsigned long)(ESP.getFreeHeap() / 1024),
            LVGL_VERSION_MAJOR,
            LVGL_VERSION_MINOR,
            LVGL_VERSION_PATCH,
            (unsigned long)(millis() / 1000)
        );

        lv_label_set_text(systemText, buf);
    }
}


static uint32_t touchCount = 0;
static uint32_t lastTouchLog = 0;

static void touchMonitor(lv_timer_t *timer) {
    lv_indev_t *dev = lv_indev_get_next(nullptr);

    while (dev) {
        if (lv_indev_get_type(dev) == LV_INDEV_TYPE_POINTER) {
            lv_point_t point = {};
            lv_indev_get_point(dev, &point);

            static int lastX = -1;
            static int lastY = -1;

            if ((point.x != lastX || point.y != lastY) &&
                millis() - lastTouchLog > 150) {

                lastTouchLog = millis();
                lastX = point.x;
                lastY = point.y;

                Serial.printf(
                    "TOUCH X=%d Y=%d\n",
                    point.x, point.y
                );
            }
        }

        dev = lv_indev_get_next(dev);
    }
}

static void canService(lv_timer_t *timer) {
    if (canStarted) pollCan();
}

static void begin() {
    prefs.begin("autoscan", false);
    metric = prefs.getBool("metric", false);
    protocolChoice = prefs.getInt("protocol", 0);

    if (protocolChoice < 0 || protocolChoice > 4)
        protocolChoice = 0;

    root = lv_scr_act();
    showPage(-1);
    lv_timer_create(update, 200, nullptr);
    lv_timer_create(canService, 20, nullptr);
    lv_timer_create(touchMonitor, 50, nullptr);

    lv_indev_t *dev = lv_indev_get_next(nullptr);
    int pointers = 0;

    while (dev) {
        if (lv_indev_get_type(dev) ==
            LV_INDEV_TYPE_POINTER) {
            pointers++;
        }

        dev = lv_indev_get_next(dev);
    }

    Serial.printf(
        "Registered touch devices: %d\n",
        pointers
    );

    Serial.printf(
        "PSRAM total: %lu bytes\n",
        (unsigned long)ESP.getPsramSize()
    );

    Serial.println("AUTO-SCAN X1 V2.1 REAL OBD-II");
    Serial.println("CAN awaits manual connection");
}

}



