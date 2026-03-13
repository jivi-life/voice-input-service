#include "VoiceInputService.h"

// 전역 종료 플래그
extern std::atomic<bool> g_running;

VoiceInputService::VoiceInputService(const WhisperStreamParams& whisper_params)
    : whisper_stream_(whisper_params)
    , gpio_button_("gpiochip4", 17, "jivi_stt_button")
    , is_stt_active_(false)
{
}

VoiceInputService::~VoiceInputService() {
    stop();
}

bool VoiceInputService::initialize() {
    LOG("GPIO STT 시스템 초기화 중...");

    // DBus 초기화 (TranscriptionResult 시그널 발송용)
    if (!initDbus()) {
        ERROR("DBus 초기화 실패");
        return false;
    }

    // Whisper 스트림 초기화
    if (!whisper_stream_.initialize()) {
        ERROR("Whisper 스트림 초기화 실패");
        return false;
    }

    // GPIO 버튼 초기화
    if (!gpio_button_.initialize()) {
        ERROR("GPIO 버튼 초기화 실패");
        return false;
    }

    // ReSpeaker LED 초기화 (싱글톤; 실패 시 경고만, LED 없이 동작)
    if (!RespeakerLed::getInstance().initialize()) {
        WARN("ReSpeaker LED 초기화 실패 (녹음 표시 LED 미동작)");
    }

    // 버튼 이벤트 콜백 설정
    gpio_button_.setCallback([this](GpioButton::ButtonEvent event) {
        handleButtonEvent(event);
    });

    // 인식 결과 콜백 설정
    whisper_stream_.setTranscriptionCallback([this](const std::vector<TranscriptionResult>& results) {
        handleTranscriptionResult(results);
    });

    LOG("GPIO STT 시스템 초기화 완료");
    return true;
}

bool VoiceInputService::initDbus() {
    try {
        // DBus 세션 버스 연결 생성 및 서비스 이름 요청
        // ServiceName 파라미터로 서비스 이름을 자동 요청
        dbus_connection_ = sdbus::createSessionBusConnection(sdbus::ServiceName(DBUS_SERVICE_NAME));
        if (!dbus_connection_) {
            ERROR("DBus 세션 버스 연결 실패");
            return false;
        }
        
        // Adaptor 생성 및 등록
        dbus_adaptor_ = std::make_unique<STTDbusAdaptor>(*dbus_connection_);
        
        // DBus 이벤트 루프 시작
        dbus_thread_ = std::thread([this]() {
            dbus_connection_->enterEventLoop();
        });
        
        LOG("DBus 초기화 완료 (서비스: %s, 경로: %s)", DBUS_SERVICE_NAME, DBUS_OBJECT_PATH);
        return true;
    } catch (const sdbus::Error& e) {
        ERROR("DBus 초기화 오류: %s - %s", e.getName().c_str(), e.getMessage().c_str());
        return false;
    }
}

void VoiceInputService::shutdownDbus() {
    if (dbus_connection_) {
        dbus_connection_->leaveEventLoop();
        if (dbus_thread_.joinable()) {
            dbus_thread_.join();
        }
        dbus_adaptor_.reset();
        dbus_connection_.reset();
        LOG("DBus 종료");
    }
}

void VoiceInputService::start() {
    if (!gpio_button_.isInitialized() || !whisper_stream_.isInitialized()) {
        ERROR("시스템이 초기화되지 않았습니다");
        return;
    }
    
    // GPIO 버튼 모니터링 시작
    gpio_button_.startMonitoring(10, 1000);  // 10ms 폴링, 1초 긴 누름
    
    LOG("\n=== GPIO STT 시스템 시작 ===");
    LOG("버튼을 눌러 음성 인식을 시작하세요.");
    LOG("Ctrl+C로 종료");
}

void VoiceInputService::stop() {
    g_running = false;

    gpio_button_.stopMonitoring();

    // STT 진행 중이면 취소
    if (is_stt_active_) {
        whisper_stream_.cancelRecording();
        // detach된 스레드이므로 join 불필요
    }

    RespeakerLed::getInstance().off();

    shutdownDbus();

    LOG("GPIO STT 시스템 중지");
}

void VoiceInputService::handleButtonEvent(GpioButton::ButtonEvent event) {
    switch (event) {
        case GpioButton::ButtonEvent::PRESS:
            LOG("버튼 눌림...");
            break;
            
        case GpioButton::ButtonEvent::RELEASE:
            LOG("버튼 떼어짐 - STT 토글");
            // 버튼을 떼어질 때 STT 상태를 토글
            if (is_stt_active_) {
                LOG("STT 취소");
                whisper_stream_.cancelRecording();
                RespeakerLed::getInstance().off();
            } else {
                LOG("STT 시작");
                RespeakerLed::getInstance().enqueueRecordingStart();
                is_stt_active_ = true;
                stt_thread_ = std::thread([this]() { sttThreadFunc(); });
                stt_thread_.detach();
            }
            break;
            
        case GpioButton::ButtonEvent::CLICK:
            // CLICK 이벤트는 PRESS -> RELEASE 순서로 발생하므로 
            // RELEASE에서 이미 처리되므로 여기서는 무시
            break;
            
        case GpioButton::ButtonEvent::LONG_PRESS:
            LOG("긴 누름 감지 - 시스템 종료");
            g_running = false;
            break;
    }
}

void VoiceInputService::handleTranscriptionResult(const std::vector<TranscriptionResult>& results) {
    LOG("\n=== 인식 결과 ===");
    for (const auto& result : results) {
        if (result.has_timestamp) {
            LOG("[%s --> %s] %s",
                WhisperStream::timestampToString(result.start_time, false).c_str(),
                WhisperStream::timestampToString(result.end_time, false).c_str(),
                result.text.c_str());
        } else {
            LOG("%s", result.text.c_str());
        }
        // DBus TranscriptionResult 시그널 발송
        if (dbus_adaptor_ && !result.text.empty()) {
            dbus_adaptor_->emitTranscriptionResult(result.text);
        }
    }
    LOG("================");
}

void VoiceInputService::sttThreadFunc() {
    std::string result = whisper_stream_.recordAndTranscribe();
    is_stt_active_ = false;
    RespeakerLed::getInstance().enqueueRecordingEnd();

    // 결과가 있으면 로그 출력 (콜백이 이미 처리했지만 추가 정보)
    if (!result.empty()) {
        LOG("계속 듣는 중... (버튼 클릭으로 중지, 긴 누름으로 종료)");
    }
}