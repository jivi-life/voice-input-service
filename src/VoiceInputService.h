#pragma once

#include "WhisperStream.h"
#include "GpioButton.h"
#include "RespeakerLed.h"
#include "dbus/STTAdaptor.h"
#include "jivi_core/common/util/log.h"
#include <sdbus-c++/sdbus-c++.h>

namespace {
    constexpr const char* DBUS_SERVICE_NAME = "com.jivi.VoiceInputService";
    constexpr const char* DBUS_OBJECT_PATH = "/com/jivi/VoiceInputService";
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

/** DBus Adaptor: com.jivi.VoiceInputService TranscriptionResult 시그널 발송 */
class STTDbusAdaptor {
public:
    STTDbusAdaptor(sdbus::IConnection& connection)
        : object_(sdbus::createObject(connection, sdbus::ObjectPath(DBUS_OBJECT_PATH)))
        , adaptor_(*object_)
    {
    }

    void emitTranscriptionResult(const std::string& text)
    {
        adaptor_.emitTranscriptionResult(text);
    }

private:
    std::unique_ptr<sdbus::IObject> object_;
    com::jivi::STT_adaptor adaptor_;
};

/**
 * @brief GPIO 버튼 기반 STT 시스템 클래스
 */
class VoiceInputService {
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
    VoiceInputService(const WhisperStreamParams& whisper_params);
    ~VoiceInputService();
    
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
