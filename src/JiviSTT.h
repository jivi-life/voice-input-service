#pragma once

#include "WhisperStream.h"
#include "GpioButton.h"
#include "RespeakerLed.h"
#include "shared_core/util/log.h"
#include "shared_core/dbus/stt/server/STT-glue.h"
#include <sdbus-c++/sdbus-c++.h>

namespace {
    constexpr const char* DBUS_SERVICE_NAME = "com.jivi.STT";
    constexpr const char* DBUS_OBJECT_PATH = "/com/jivi/STT";
}

#include <chrono>
#include <cstdio>
#include <memory>
#include <string>
#include <thread>
#include <vector>
#include <iostream>
#include <sstream>
#include <iomanip>
#include <atomic>
#include <signal.h>

/** DBus Adaptor: com.jivi.STT TranscriptionResult 시그널 발송 */
class STTDbusAdaptor : public sdbus::AdaptorInterfaces<com::jivi::STT_adaptor> {
public:
    STTDbusAdaptor(sdbus::IConnection& connection)
        : AdaptorInterfaces(connection, sdbus::ObjectPath(DBUS_OBJECT_PATH))
    {
        registerAdaptor();
    }
    
    ~STTDbusAdaptor()
    {
        unregisterAdaptor();
    }
};

/**
 * @brief GPIO 버튼 기반 STT 시스템 클래스
 */
class JiviSTT {
private:
    WhisperStream whisper_stream_;
    GpioButton gpio_button_;

    // DBus (TranscriptionResult 시그널 발송)
    std::unique_ptr<sdbus::IConnection> dbus_connection_;
    std::unique_ptr<STTDbusAdaptor> dbus_adaptor_;
    std::thread dbus_thread_;

    // STT 스레드 관리
    std::thread stt_thread_;
    std::atomic<bool> is_stt_active_;
    
public:
    JiviSTT(const WhisperStreamParams& whisper_params);
    ~JiviSTT();
    
    bool initialize();
    void start();
    void stop();
    
private:
    void handleButtonEvent(GpioButton::ButtonEvent event);
    void handleTranscriptionResult(const std::vector<TranscriptionResult>& results);
    void sttThreadFunc();

    bool initDbus();
    void shutdownDbus();
};
