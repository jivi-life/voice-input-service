#pragma once

#include "WhisperStream.h"
#include "GpioButton.h"
#include "shared_core/util/log.h"

#include <chrono>
#include <cstdio>
#include <string>
#include <thread>
#include <vector>
#include <iostream>
#include <sstream>
#include <iomanip>
#include <atomic>
#include <signal.h>

/**
 * @brief GPIO 버튼 기반 STT 시스템 클래스
 */
class JiviSTT {
private:
    WhisperStream whisper_stream_;
    GpioButton gpio_button_;
    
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
};
