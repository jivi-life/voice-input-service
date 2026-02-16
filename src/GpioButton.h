#ifndef GPIO_BUTTON_H
#define GPIO_BUTTON_H

#include <gpiod.h>
#include <string>
#include <functional>
#include <thread>
#include <atomic>
#include <chrono>

/**
 * @brief GPIO 버튼을 관리하는 클래스
 * 
 * 이 클래스는 libgpiod를 사용하여 GPIO 핀에 연결된 버튼의 상태를 읽고
 * 버튼 이벤트를 처리할 수 있는 기능을 제공합니다.
 */
class GpioButton {
public:
    /**
     * @brief 버튼 상태 열거형
     */
    enum class ButtonState {
        PRESSED = 0,  // 버튼이 눌린 상태 (LOW)
        RELEASED = 1  // 버튼이 떼어진 상태 (HIGH, 풀업 저항 사용)
    };

    /**
     * @brief 버튼 이벤트 타입
     */
    enum class ButtonEvent {
        PRESS,      // 버튼이 눌렸을 때
        RELEASE,    // 버튼이 떼어졌을 때
        CLICK,      // 짧은 클릭 (눌렀다 뗐을 때)
        LONG_PRESS  // 긴 누름
    };

    /**
     * @brief 버튼 이벤트 콜백 함수 타입
     */
    using ButtonCallback = std::function<void(ButtonEvent event)>;

    /**
     * @brief 생성자
     * 
     * @param chipname GPIO 칩 이름 (예: "gpiochip4")
     * @param lineNum GPIO 라인 번호 (BCM 번호)
     * @param consumerName GPIO 라인 사용자 이름
     */
    GpioButton(const std::string& chipname = "gpiochip4", 
               unsigned int lineNum = 17, 
               const std::string& consumerName = "gpio_button");

    /**
     * @brief 소멸자
     */
    ~GpioButton();

    /**
     * @brief GPIO 버튼 초기화
     * 
     * @return true 초기화 성공
     * @return false 초기화 실패
     */
    bool initialize();

    /**
     * @brief 현재 버튼 상태 읽기
     * 
     * @return ButtonState 현재 버튼 상태
     */
    ButtonState readState();

    /**
     * @brief 버튼 이벤트 콜백 설정
     * 
     * @param callback 이벤트 발생 시 호출될 콜백 함수
     */
    void setCallback(const ButtonCallback& callback);

    /**
     * @brief 버튼 모니터링 시작
     * 
     * 별도 스레드에서 버튼 상태를 주기적으로 확인하고 이벤트를 발생시킵니다.
     * 
     * @param pollIntervalMs 폴링 간격 (밀리초)
     * @param longPressTimeMs 긴 누름으로 인식할 시간 (밀리초)
     */
    void startMonitoring(int pollIntervalMs = 10, int longPressTimeMs = 1000);

    /**
     * @brief 버튼 모니터링 중지
     */
    void stopMonitoring();

    /**
     * @brief 디바운싱 시간 설정
     * 
     * @param debounceTimeMs 디바운싱 시간 (밀리초)
     */
    void setDebounceTime(int debounceTimeMs);

    /**
     * @brief 현재 설정 정보 출력
     */
    void printConfig() const;

    /**
     * @brief 초기화 상태 확인
     * 
     * @return true 초기화됨
     * @return false 초기화되지 않음
     */
    bool isInitialized() const { return initialized_; }

private:
    // GPIO 설정
    std::string chipname_;
    unsigned int lineNum_;
    std::string consumerName_;
    
    // libgpiod 객체들
    gpiod_chip* chip_;
    gpiod_line_request* request_;
    
    // 상태 관리
    bool initialized_;
    ButtonState lastState_;
    std::chrono::steady_clock::time_point lastChangeTime_;
    std::chrono::steady_clock::time_point pressStartTime_;
    
    // 콜백 및 모니터링
    ButtonCallback callback_;
    std::thread monitoringThread_;
    std::atomic<bool> monitoring_;
    
    // 설정
    int debounceTimeMs_;
    int pollIntervalMs_;
    int longPressTimeMs_;
    
    /**
     * @brief 모니터링 스레드 함수
     */
    void monitoringLoop();
    
    /**
     * @brief 버튼 상태 변화 처리
     * 
     * @param newState 새로운 버튼 상태
     */
    void handleStateChange(ButtonState newState);
    
    /**
     * @brief 리소스 정리
     */
    void cleanup();
};

#endif // GPIO_BUTTON_H
