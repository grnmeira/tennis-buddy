#include <M5Unified.h>
#include <WiFi.h>
#include <WiFiAP.h>
#include <WiFiClient.h>

#include <iot_button.h>
#include <button_gpio.h>

#include <deque>

#include <scoremodel.hpp>

class TimeProvider {
public:
    virtual long unsigned int now() = 0;
};

class MatchLogger {
public:
    enum class EventType {
        POINT_WON_PLAYER1,
        POINT_WON_PLAYER2,
    };

    struct Event {
        long unsigned int time;
        EventType type;
    };

    MatchLogger(std::shared_ptr<TimeProvider> timeProvider)
        : timeProvider(timeProvider) {}

    void logEvent(EventType type) {
        events.push_back({ timeProvider->now(), type });
    }

    void undo() {
        if (events.size() > 0) {
            events.pop_back();
        }
    }

    std::string generateCSV() {
        std::string output;
        for (const auto& e : events) {
            output += std::to_string(e.time);
            switch(e.type) {
                case EventType::POINT_WON_PLAYER1:
                    output += ",POINT_WON_PLAYER1\n";
                    break;
                case EventType::POINT_WON_PLAYER2:
                    output += ",POINT_WON_PLAYER2\n";
                    break;
            }
        }
        return output;
    }

    // shouldn't expose deque here
    std::deque<Event>& getEvents() {
        return events;
    }
private:
    std::deque<Event> events;
    std::shared_ptr<TimeProvider> timeProvider;
};

class UI {
public:
    virtual void init() = 0;
    virtual void update() = 0;
};

class Syncer {
public:
    virtual void syncAndWait(const std::string& csv) = 0;
    virtual bool isSyncing() = 0;
};

class UIImpl: public UI {
public:
    UIImpl(std::shared_ptr<TennisMatchModel> scoreModel,
           std::shared_ptr<Syncer> syncer)
        : scoreModel(scoreModel),
          syncer(syncer) {}

    void init() override {
        M5.Display.begin();
        M5.Display.setBrightness(50);

        M5.Display.fillScreen(TFT_WHITE);

        M5.Display.setTextSize(2);
        M5.Display.setTextColor(TFT_BLACK, TFT_WHITE);
    }

    void update() override {
        // Battery
        const auto summary = scoreModel->getMatchSummary();
        const auto p1Score = scoreModel->gameScoreToString(summary.currentGameP1);
        const auto p2Score = scoreModel->gameScoreToString(summary.currentGameP2);

        M5.Display.setTextSize(2);
        const auto batteryLevel = M5.Power.getBatteryLevel();
        M5.Display.progressBar(3, 3, 50, 20, batteryLevel);
        M5.Display.drawNumber(batteryLevel, 60, 5);
        M5.Display.setTextSize(1);
        if (M5.Power.isCharging()) {
            M5.Display.drawString("charging", 90, 10);
        }

        // Game display
        M5.Display.setTextSize(3);
        M5.Display.drawString((p1Score + "  " + p2Score).c_str(), 10, 43);

        // Sets display
        int padding = 10;
        for (const auto set : summary.sets) {
            M5.Display.drawNumber(set.scoreP1, padding, 83);
            M5.Display.drawNumber(set.scoreP2, padding, 113);
            padding += 20;
        }
    }
private:
    std::shared_ptr<TennisMatchModel> scoreModel;
    std::shared_ptr<Syncer> syncer;
};

class TimeProviderImpl: public TimeProvider {
public:
    long unsigned int now() override {
        return millis();
    }
};

class WiFiSyncer: public Syncer {
public:
    void syncAndWait(const std::string& csv) override {
        M5.Display.setTextSize(1);
        M5.Display.clear(TFT_WHITE);
        M5.Display.drawCenterString("syncing...", 75, 60);
        WiFiServer server(80);
        WiFi.softAP("tennis-buddy-2", "coisalouca");
        IPAddress myIP = WiFi.softAPIP();
        server.begin();
        WiFiClient client;
        while (true) {
            while (!(client = server.available())) {
                delay(500);
            }
            while (client.connected()) {
                if (client.available()) {
                    String request = client.readStringUntil('\n');
                    if (request == "\r") break;
                }
            }
            client.println("HTTP/1.1 200 OK");
            client.println("Content-Type: text/csv");
            client.println("Content-Disposition: attachment; filename=\"matches.csv\"");
            client.println();
            client.print(csv.c_str());
        }
    }

    bool isSyncing() override {
        return true;
    }
};

class Application {
public:
    virtual void init() {};
    virtual void onButtonASingleClicked() {};
    virtual void onButtonADoubleClicked() {};
    virtual void onButtonALongPressed() {};
    virtual void onButtonBSingleClicked() {};
    virtual void onButtonBDoubleClicked() {};
    virtual void onButtonBLongPressed() {};
};

class ApplicationImpl: public Application{
public:
    ApplicationImpl(std::shared_ptr<TennisMatchModel> score,
                    std::shared_ptr<UI> ui,
                    std::shared_ptr<MatchLogger> matchLogger,
                    std::shared_ptr<Syncer> syncer)
        : score(score),
          ui(ui), 
          matchLogger(matchLogger),
          syncer(syncer) { }

    void init() override {
        ui->init();
        ui->update();
    }

    void onButtonASingleClicked() override {
        matchLogger->logEvent(MatchLogger::EventType::POINT_WON_PLAYER2);
        score->registerPoint(TennisMatchModel::Player::PLAYER2);
        ui->update();
    };

    void onButtonADoubleClicked() override {
        matchLogger->logEvent(MatchLogger::EventType::POINT_WON_PLAYER1);
        score->registerPoint(TennisMatchModel::Player::PLAYER1);
        ui->update();
    };

    void onButtonBSingleClicked() override {
        undo();
    }

    void onButtonBLongPressed() override {
        const auto csv = matchLogger->generateCSV();
        syncer->syncAndWait(csv);
    };
private:
    void undo() {
        matchLogger->undo();
        score->reset();
        for (const auto& event : matchLogger->getEvents()) {
            switch(event.type) {
                case MatchLogger::EventType::POINT_WON_PLAYER1:
                    score->registerPoint(TennisMatchModel::Player::PLAYER1);
                    break;
                case MatchLogger::EventType::POINT_WON_PLAYER2:
                    score->registerPoint(TennisMatchModel::Player::PLAYER2);
                    break;
            }
        }
        ui->update();
    }
    std::shared_ptr<TennisMatchModel> score;
    std::shared_ptr<UI> ui;
    std::shared_ptr<MatchLogger> matchLogger;
    std::shared_ptr<Syncer> syncer;
};

const byte btnAPin = 11;
const byte btnBPin = 12;
int count = 0;

enum class EventType {
    ButtonAClicked,
    ButtonADoubleClicked,
    ButtonALongPressed,
    ButtonBClicked,
    ButtonBDoubleClicked,
    ButtonBLongPressed,
    GoToSleep,
};

QueueHandle_t mainEventQueue;

button_handle_t btnA;
button_handle_t btnB;
TimerHandle_t idleTimer;

volatile bool ignoreWakeButton = false;

void buttonEventCallback(void* button_handle, void* usr_data) {
    if (ignoreWakeButton) {
        ignoreWakeButton = false;
        return;
    }
    auto event = static_cast<EventType>(reinterpret_cast<intptr_t>(usr_data));
    xQueueSendToBack(mainEventQueue, &event, 0);
}

void IRAM_ATTR idleTimerCallback(TimerHandle_t timer) {
    auto event = EventType::GoToSleep;
    xQueueSendToBackFromISR(mainEventQueue, &event, nullptr);
}

std::shared_ptr<Application> app;

void sleep() {
    iot_button_stop();            // pause button scanning so the CPU can light-sleep
    M5.Display.sleep();
    gpio_wakeup_enable(GPIO_NUM_11, GPIO_INTR_LOW_LEVEL);
    xTimerStop(idleTimer, 0);
    esp_sleep_enable_gpio_wakeup();
    esp_light_sleep_start();
    gpio_wakeup_disable(GPIO_NUM_11);
    esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
    M5.Display.wakeup();
    ignoreWakeButton = true;     // swallow the button press that woke the device
    iot_button_resume();          // resume button scanning
    xTimerStart(idleTimer, 0);
}

void setup() {
    auto cfg = M5.config();
    M5.begin(cfg);

    auto score = std::make_shared<TennisMatchModel>();
    auto timeProvider = std::make_shared<TimeProviderImpl>();
    auto matchLogger = std::make_shared<MatchLogger>(timeProvider);
    auto syncer = std::make_shared<WiFiSyncer>();
    auto ui = std::make_shared<UIImpl>(score, 
                                       syncer);
    app = std::make_shared<ApplicationImpl>(score, 
                                            ui, 
                                            matchLogger,
                                            syncer);
    app->init();

    mainEventQueue = xQueueCreate(10, sizeof(EventType));

    idleTimer = xTimerCreate("idleTimer", 5000, pdFALSE, 0, idleTimerCallback);

    const button_config_t btn_cfg = {
        .long_press_time = 1000,      // Long press time in milliseconds
        .short_press_time = 200,      // Short press time in milliseconds
    };
    const button_gpio_config_t btnAGpioCfg = {
        .gpio_num = btnAPin,          // GPIO 11, active low (pressed pulls the pin low)
        .active_level = 0,
    };
    const button_gpio_config_t btnBGpioCfg = {
        .gpio_num = btnBPin,          // GPIO 12, active low
        .active_level = 0,
    };
    iot_button_new_gpio_device(&btn_cfg, &btnAGpioCfg, &btnA);
    iot_button_new_gpio_device(&btn_cfg, &btnBGpioCfg, &btnB);

    iot_button_register_cb(btnA, BUTTON_SINGLE_CLICK, nullptr, buttonEventCallback,
                           reinterpret_cast<void*>(static_cast<intptr_t>(EventType::ButtonAClicked)));
    iot_button_register_cb(btnA, BUTTON_DOUBLE_CLICK, nullptr, buttonEventCallback,
                           reinterpret_cast<void*>(static_cast<intptr_t>(EventType::ButtonADoubleClicked)));
    iot_button_register_cb(btnB, BUTTON_SINGLE_CLICK, nullptr, buttonEventCallback,
                           reinterpret_cast<void*>(static_cast<intptr_t>(EventType::ButtonBClicked)));
    iot_button_register_cb(btnB, BUTTON_LONG_PRESS_START, nullptr, buttonEventCallback,
                           reinterpret_cast<void*>(static_cast<intptr_t>(EventType::ButtonBLongPressed)));
}

void loop() {
    EventType receivedEvent;
    if(xQueueReceive(mainEventQueue, &receivedEvent, portMAX_DELAY) == pdPASS)
    {
        switch(receivedEvent) {
            case EventType::ButtonAClicked:
                xTimerReset(idleTimer, 0);
                app->onButtonASingleClicked();
                break;
            case EventType::ButtonBClicked:
                xTimerReset(idleTimer, 0);
                app->onButtonBSingleClicked();
                break;
            case EventType::ButtonADoubleClicked:
                xTimerReset(idleTimer, 0);
                app->onButtonADoubleClicked();
                break;
            case EventType::ButtonBLongPressed:
                xTimerReset(idleTimer, 0);
                app->onButtonBLongPressed();
                break;
            case EventType::GoToSleep:
                sleep();
                break;
        }
    }
}