#pragma once

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <functional>
#include <mutex>
#include <queue>
#include <string>
#include <thread>
#include <vector>

/**
 * @brief ReSpeaker 2-Mics Pi HAT V2.0 온보드 APA102 LED 제어 클래스 (싱글톤 + 전용 워커 스레드)
 *
 * SPI를 통해 3개의 APA102 RGB LED를 제어합니다.
 * 모든 LED 작업은 내부 작업 큐에 넣어지며, 단일 워커 스레드에서 순서대로 실행됩니다.
 * 호출부는 스레드를 생성하지 않고 API만 호출하면 됩니다.
 *
 * 확장: 새 점등 방식은 Step 배열을 정의한 뒤 enqueueSequence() 또는 playSequence()로 넣으면 됨.
 */
class RespeakerLed
{
public:
    /** ReSpeaker 2-Mics Pi HAT 기본 LED 개수 */
    static constexpr int DEFAULT_LED_COUNT = 3;

    /** LED 하나의 RGB (인덱스 0=1번, 1=2번, 2=3번) */
    struct Rgb
    {
        uint8_t r = 0;
        uint8_t g = 0;
        uint8_t b = 0;
    };

    /**
     * 시퀀스 한 스텝: 3개 LED 색 + 이 상태를 유지할 시간(ms).
     * durationMs가 0이면 즉시 다음 스텝(마지막 스텝이면 유지).
     */
    struct Step
    {
        Rgb leds[DEFAULT_LED_COUNT];
        int durationMs = 0;
    };

    /**
     * @brief 싱글톤 인스턴스 반환
     */
    static RespeakerLed& getInstance();

    /**
     * @brief 생성자/소멸자 (외부에서 직접 호출 불가; getInstance 사용)
     */
    RespeakerLed(const RespeakerLed&) = delete;
    RespeakerLed& operator=(const RespeakerLed&) = delete;

    /**
     * @brief SPI 장치 열기 및 초기화 (워커 스레드 시작)
     *
     * @return true 초기화 성공
     * @return false 초기화 실패 (장치 없음 또는 권한 부족)
     */
    bool initialize();

    /**
     * @brief 모든 LED 끄기 (대기 중인 시퀀스는 취소되고 곧바로 소등)
     * 워커가 다른 작업 중이면 해당 작업 종료 후 소등됩니다.
     *
     * @return true 작업 큐에 반영됨 (실제 소등은 워커가 수행)
     */
    bool off();

    /**
     * @brief 녹음 시작 표시를 큐에 넣음 (1→2→3번 빨·노·초 250ms씩, 이후 3번만 초록)
     * 논블로킹; 워커가 순서대로 재생합니다.
     */
    void enqueueRecordingStart();

    /**
     * @brief 녹음 종료 표시를 큐에 넣음 (3→2→1번 초·노·빨 250ms씩 후 소등)
     * 논블로킹.
     */
    void enqueueRecordingEnd();

    /**
     * @brief 시퀀스를 큐에 넣어 재생 (논블로킹)
     * 새 점등 방식을 추가할 때 Step 배열만 정의해 이 함수로 넣으면 됨.
     */
    void enqueueSequence(std::vector<Step> steps);

    /**
     * @brief 시퀀스 재생 (동기; 워커 스레드에서만 사용하거나 테스트용)
     * 내부 구현용. 일반 호출은 enqueueSequence 사용.
     */
    bool playSequence(const std::vector<Step>& steps);

    /**
     * @brief 지정한 LED 하나만 RGB 색으로 설정 (나머지는 기존 상태 유지)
     *
     * @param index LED 인덱스 (0=1번, 1=2번, 2=3번)
     * @param r Red (0-255)
     * @param g Green (0-255)
     * @param b Blue (0-255)
     * @param brightness 밝기 0-31 (기본 10)
     * @return true 전송 성공
     * @return false 전송 실패 또는 미초기화
     */
    bool setLed(int index, uint8_t r, uint8_t g, uint8_t b, uint8_t brightness = 10);

    /**
     * @brief 모든 LED를 동일한 RGB 색으로 설정
     *
     * @param r Red (0-255)
     * @param g Green (0-255)
     * @param b Blue (0-255)
     * @param brightness 밝기 0-31 (기본 10)
     * @return true 전송 성공
     * @return false 전송 실패 또는 미초기화
     */
    bool setColor(uint8_t r, uint8_t g, uint8_t b, uint8_t brightness = 10);

    /**
     * @brief 초기화 여부
     */
    bool isInitialized() const { return _initialized; }

private:
    RespeakerLed();
    ~RespeakerLed();

    std::string _spidevPath;
    int _ledCount;
    int _fd;
    bool _initialized;
    int _frameLen;
    mutable std::mutex _mutex;

    /** 작업 큐 및 워커 스레드 */
    std::queue<std::function<void()>> _jobQueue;
    std::mutex _queueMutex;
    std::condition_variable _queueCv;
    std::atomic<bool> _workerRunning;
    std::thread _workerThread;

    void workerLoop();
    void enqueueJob(std::function<void()> job);
    /** SPI로 LED 소등 (mutex만 사용, 큐 미사용) */
    bool doOff();

    /** APA102 프레임 버퍼 (start + LED*4 + end) */
    static constexpr int MAX_LEDS = 16;
    static constexpr int FRAME_BYTES = 4 + MAX_LEDS * 4 + 4;
    uint8_t _frameBuf[FRAME_BYTES];

    /** LED별 현재 색 (buildFrame에서 사용) */
    uint8_t _ledR[MAX_LEDS];
    uint8_t _ledG[MAX_LEDS];
    uint8_t _ledB[MAX_LEDS];

    void buildFrame(uint8_t brightness = 10);
    bool writeFrame();
    bool applyStep(const Step& step);

    /** 워커 전용: 녹음 시작/종료 시퀀스 본문 */
    void runRecordingStartSequence();
    void runRecordingEndSequence();
};
