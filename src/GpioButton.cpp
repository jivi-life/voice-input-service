#include "GpioButton.h"
#include "common/util/log.h"
#include <iostream>
#include <stdexcept>

GpioButton::GpioButton(const std::string& chipname, 
                       unsigned int lineNum, 
                       const std::string& consumerName)
    : chipname_(chipname)
    , lineNum_(lineNum)
    , consumerName_(consumerName)
    , chip_(nullptr)
    , line_(nullptr)
    , initialized_(false)
    , lastState_(ButtonState::RELEASED)
    , monitoring_(false)
    , debounceTimeMs_(50)
    , pollIntervalMs_(10)
    , longPressTimeMs_(1000)
{
}

GpioButton::~GpioButton() {
    stopMonitoring();
    cleanup();
}

bool GpioButton::initialize() {
    if (initialized_) {
        LOG("GPIO 버튼이 이미 초기화되었습니다.");
        return true;
    }

    // GPIO 칩 열기
    chip_ = gpiod_chip_open_by_name(chipname_.c_str());
    if (!chip_) {
        ERROR("GPIO 칩 열기 실패: %s", chipname_.c_str());
        return false;
    }

    // GPIO 라인 가져오기
    line_ = gpiod_chip_get_line(chip_, lineNum_);
    if (!line_) {
        ERROR("GPIO 라인 가져오기 실패: %d", lineNum_);
        cleanup();
        return false;
    }

    // 입력 모드로 설정 (풀업 저항 활성화)
    if (gpiod_line_request_input_flags(line_, consumerName_.c_str(), 
                                       GPIOD_LINE_REQUEST_FLAG_BIAS_PULL_UP) < 0) {
        ERROR("GPIO 라인을 입력 모드로 설정 실패");
        cleanup();
        return false;
    }

    // 초기 상태 읽기
    int val = gpiod_line_get_value(line_);
    if (val < 0) {
        ERROR("초기 GPIO 값 읽기 실패");
        cleanup();
        return false;
    }

    lastState_ = static_cast<ButtonState>(val);
    lastChangeTime_ = std::chrono::steady_clock::now();
    
    initialized_ = true;
    LOG("GPIO 버튼 초기화 성공 (칩: %s, 라인: %d)", chipname_.c_str(), lineNum_);
    
    return true;
}

GpioButton::ButtonState GpioButton::readState() {
    if (!initialized_) {
        ERROR("GPIO 버튼이 초기화되지 않았습니다.");
        throw std::runtime_error("GPIO 버튼이 초기화되지 않았습니다.");
    }

    int val = gpiod_line_get_value(line_);
    if (val < 0) {
        ERROR("GPIO 값 읽기 실패");
        throw std::runtime_error("GPIO 값 읽기 실패");
    }

    return static_cast<ButtonState>(val);
}

void GpioButton::setCallback(const ButtonCallback& callback) {
    callback_ = callback;
}

void GpioButton::startMonitoring(int pollIntervalMs, int longPressTimeMs) {
    if (!initialized_) {
        ERROR("GPIO 버튼이 초기화되지 않았습니다.");
        return;
    }

    if (monitoring_) {
        WARN("버튼 모니터링이 이미 실행 중입니다.");
        return;
    }

    pollIntervalMs_ = pollIntervalMs;
    longPressTimeMs_ = longPressTimeMs;
    
    monitoring_ = true;
    monitoringThread_ = std::thread(&GpioButton::monitoringLoop, this);
    
    LOG("버튼 모니터링 시작 (폴링 간격: %dms, 긴 누름 시간: %dms)", pollIntervalMs, longPressTimeMs);
}

void GpioButton::stopMonitoring() {
    if (monitoring_) {
        monitoring_ = false;
        if (monitoringThread_.joinable()) {
            monitoringThread_.join();
        }
        LOG("버튼 모니터링 중지");
    }
}

void GpioButton::setDebounceTime(int debounceTimeMs) {
    debounceTimeMs_ = debounceTimeMs;
}

void GpioButton::printConfig() const {
    LOG("=== GPIO 버튼 설정 ===");
    LOG("칩 이름: %s", chipname_.c_str());
    LOG("라인 번호: %d", lineNum_);
    LOG("사용자 이름: %s", consumerName_.c_str());
    LOG("디바운스 시간: %dms", debounceTimeMs_);
    LOG("폴링 간격: %dms", pollIntervalMs_);
    LOG("긴 누름 시간: %dms", longPressTimeMs_);
    LOG("초기화 상태: %s", initialized_ ? "완료" : "미완료");
    LOG("모니터링 상태: %s", monitoring_ ? "실행 중" : "중지");
    LOG("===================");
}

void GpioButton::monitoringLoop() {
    ButtonState currentState;
    bool longPressTriggered = false;
    
    while (monitoring_) {
        try {
            currentState = readState();
            
            // 상태 변화 감지
            if (currentState != lastState_) {
                auto now = std::chrono::steady_clock::now();
                auto timeSinceLastChange = std::chrono::duration_cast<std::chrono::milliseconds>(
                    now - lastChangeTime_).count();
                
                // 디바운싱 체크
                if (timeSinceLastChange >= debounceTimeMs_) {
                    handleStateChange(currentState);
                    lastState_ = currentState;
                    lastChangeTime_ = now;
                    
                    // 버튼이 눌렸을 때 긴 누름 타이머 시작
                    if (currentState == ButtonState::PRESSED) {
                        pressStartTime_ = now;
                        longPressTriggered = false;
                    }
                }
            }
            // 버튼이 계속 눌려있는 상태에서 긴 누름 체크
            else if (currentState == ButtonState::PRESSED && !longPressTriggered) {
                auto now = std::chrono::steady_clock::now();
                auto pressDuration = std::chrono::duration_cast<std::chrono::milliseconds>(
                    now - pressStartTime_).count();
                
                if (pressDuration >= longPressTimeMs_) {
                    if (callback_) {
                        callback_(ButtonEvent::LONG_PRESS);
                    }
                    longPressTriggered = true;
                }
            }
            
        } catch (const std::exception& e) {
            ERROR("모니터링 중 오류 발생: %s", e.what());
            break;
        }
        
        std::this_thread::sleep_for(std::chrono::milliseconds(pollIntervalMs_));
    }
}

void GpioButton::handleStateChange(ButtonState newState) {
    if (!callback_) {
        return;
    }
    
    if (newState == ButtonState::PRESSED) {
        // 버튼 눌림
        callback_(ButtonEvent::PRESS);
    } else {
        // 버튼 떼어짐
        callback_(ButtonEvent::RELEASE);
        
        // 짧은 클릭인지 확인 (긴 누름이 아닌 경우)
        auto now = std::chrono::steady_clock::now();
        auto pressDuration = std::chrono::duration_cast<std::chrono::milliseconds>(
            now - pressStartTime_).count();
        
        if (pressDuration < longPressTimeMs_) {
            callback_(ButtonEvent::CLICK);
        }
    }
}

void GpioButton::cleanup() {
    if (line_) {
        gpiod_line_release(line_);
        line_ = nullptr;
    }
    
    if (chip_) {
        gpiod_chip_close(chip_);
        chip_ = nullptr;
    }
    
    initialized_ = false;
}
