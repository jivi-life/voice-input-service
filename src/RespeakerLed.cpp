#include "RespeakerLed.h"
#include "shared_core/common/util/log.h"

#include <chrono>
#include <cstring>
#include <fcntl.h>
#include <unistd.h>

#include <sys/ioctl.h>
#include <linux/spi/spidev.h>

namespace
{
    constexpr uint32_t SPI_SPEED_HZ = 4000000;
    constexpr uint8_t APA102_START_FRAME[4] = { 0x00, 0x00, 0x00, 0x00 };
    constexpr uint8_t APA102_END_FRAME[4] = { 0xFF, 0xFF, 0xFF, 0xFF };
    constexpr int SEQUENCE_MS = 250;
}

RespeakerLed& RespeakerLed::getInstance()
{
    static RespeakerLed instance;
    return instance;
}

RespeakerLed::RespeakerLed()
    : _spidevPath("/dev/spidev0.0")
    , _ledCount(DEFAULT_LED_COUNT)
    , _fd(-1)
    , _initialized(false)
    , _frameLen(0)
    , _workerRunning(false)
{
    std::memset(_frameBuf, 0, sizeof(_frameBuf));
    std::memset(_ledR, 0, sizeof(_ledR));
    std::memset(_ledG, 0, sizeof(_ledG));
    std::memset(_ledB, 0, sizeof(_ledB));
}

RespeakerLed::~RespeakerLed()
{
    _workerRunning = false;
    _queueCv.notify_all();
    if (_workerThread.joinable())
        _workerThread.join();
    if (_fd >= 0)
    {
        doOff();
        close(_fd);
        _fd = -1;
    }
    _initialized = false;
}

void RespeakerLed::workerLoop()
{
    while (_workerRunning)
    {
        std::function<void()> job;
        {
            std::unique_lock<std::mutex> lock(_queueMutex);
            _queueCv.wait(lock, [this] {
                return !_jobQueue.empty() || !_workerRunning;
            });
            if (!_workerRunning)
                break;
            job = std::move(_jobQueue.front());
            _jobQueue.pop();
        }
        if (job)
            job();
    }
}

void RespeakerLed::enqueueJob(std::function<void()> job)
{
    if (!job)
        return;
    std::lock_guard<std::mutex> lock(_queueMutex);
    _jobQueue.push(std::move(job));
    _queueCv.notify_one();
}

bool RespeakerLed::doOff()
{
    std::lock_guard<std::mutex> lock(_mutex);
    if (!_initialized || _fd < 0)
        return false;
    std::memset(_ledR, 0, sizeof(_ledR));
    std::memset(_ledG, 0, sizeof(_ledG));
    std::memset(_ledB, 0, sizeof(_ledB));
    buildFrame(0);
    return writeFrame();
}

bool RespeakerLed::initialize()
{
    if (_initialized)
    {
        LOG("RespeakerLed가 이미 초기화되었습니다.");
        return true;
    }

    _fd = open(_spidevPath.c_str(), O_RDWR);
    if (_fd < 0)
    {
        ERROR("RespeakerLed: SPI 장치 열기 실패: %s", _spidevPath.c_str());
        return false;
    }

    uint8_t mode = SPI_MODE_0;
    if (ioctl(_fd, SPI_IOC_WR_MODE, &mode) < 0)
    {
        WARN("RespeakerLed: SPI 모드 설정 실패 (기본 모드 사용)");
    }

    uint32_t speed = SPI_SPEED_HZ;
    if (ioctl(_fd, SPI_IOC_WR_MAX_SPEED_HZ, &speed) < 0)
    {
        WARN("RespeakerLed: SPI 속도 설정 실패");
    }

    _frameLen = 4 + _ledCount * 4 + 4;
    _initialized = true;
    LOG("RespeakerLed 초기화 완료: %s, LED %d개", _spidevPath.c_str(), _ledCount);
    doOff();

    _workerRunning = true;
    _workerThread = std::thread(&RespeakerLed::workerLoop, this);

    return true;
}

bool RespeakerLed::writeFrame()
{
    if (!_initialized || _fd < 0)
        return false;
    ssize_t n = write(_fd, _frameBuf, static_cast<size_t>(_frameLen));
    if (n != _frameLen)
    {
        ERROR("RespeakerLed: SPI 전송 실패 (쓴 바이트: %zd, 기대: %d)", n, _frameLen);
        return false;
    }
    return true;
}

void RespeakerLed::buildFrame(uint8_t brightness)
{
    std::memcpy(_frameBuf, APA102_START_FRAME, 4);
    const uint8_t br = brightness <= 31 ? brightness : 31;
    const uint8_t first = 0xE0 | br;
    for (int i = 0; i < _ledCount; i++)
    {
        int o = 4 + i * 4;
        _frameBuf[o + 0] = first;
        _frameBuf[o + 1] = _ledB[i];
        _frameBuf[o + 2] = _ledG[i];
        _frameBuf[o + 3] = _ledR[i];
    }
    std::memcpy(_frameBuf + 4 + _ledCount * 4, APA102_END_FRAME, 4);
}

bool RespeakerLed::applyStep(const Step& step)
{
    const int n = _ledCount < DEFAULT_LED_COUNT ? _ledCount : DEFAULT_LED_COUNT;
    for (int i = 0; i < n; i++)
    {
        _ledR[i] = step.leds[i].r;
        _ledG[i] = step.leds[i].g;
        _ledB[i] = step.leds[i].b;
    }
    buildFrame(10);
    return writeFrame();
}

bool RespeakerLed::playSequence(const std::vector<Step>& steps)
{
    for (const auto& step : steps)
    {
        {
            std::lock_guard<std::mutex> lock(_mutex);
            if (!_initialized)
                return false;
            if (!applyStep(step))
                return false;
        }
        if (step.durationMs > 0)
            std::this_thread::sleep_for(std::chrono::milliseconds(step.durationMs));
    }
    return true;
}

bool RespeakerLed::off()
{
    if (!_initialized)
        return false;
    {
        std::lock_guard<std::mutex> lock(_queueMutex);
        while (!_jobQueue.empty())
            _jobQueue.pop();
        _jobQueue.push([this]() { doOff(); });
    }
    _queueCv.notify_one();
    return true;
}

bool RespeakerLed::setLed(int index, uint8_t r, uint8_t g, uint8_t b, uint8_t brightness)
{
    std::lock_guard<std::mutex> lock(_mutex);
    if (!_initialized || index < 0 || index >= _ledCount)
        return false;
    _ledR[index] = r;
    _ledG[index] = g;
    _ledB[index] = b;
    buildFrame(brightness);
    return writeFrame();
}

bool RespeakerLed::setColor(uint8_t r, uint8_t g, uint8_t b, uint8_t brightness)
{
    std::lock_guard<std::mutex> lock(_mutex);
    if (!_initialized)
        return false;
    for (int i = 0; i < _ledCount; i++)
    {
        _ledR[i] = r;
        _ledG[i] = g;
        _ledB[i] = b;
    }
    buildFrame(brightness);
    return writeFrame();
}

void RespeakerLed::enqueueRecordingStart()
{
    enqueueJob([this]() { runRecordingStartSequence(); });
}

void RespeakerLed::enqueueRecordingEnd()
{
    enqueueJob([this]() { runRecordingEndSequence(); });
}

void RespeakerLed::enqueueSequence(std::vector<Step> steps)
{
    enqueueJob([this, steps]() { playSequence(steps); });
}

void RespeakerLed::runRecordingStartSequence()
{
    static const std::vector<Step> sequence = {
        { { { 255, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, SEQUENCE_MS },   // 1번 빨강
        { { { 255, 0, 0 }, { 255, 255, 0 }, { 0, 0, 0 } }, SEQUENCE_MS }, // 2번 노랑
        { { { 255, 0, 0 }, { 255, 255, 0 }, { 0, 255, 0 } }, SEQUENCE_MS }, // 3번 초록
        { { { 0, 0, 0 }, { 0, 0, 0 }, { 0, 255, 0 } }, 0 }               // 녹음 중: 3번만 초록
    };
    playSequence(sequence);
}

void RespeakerLed::runRecordingEndSequence()
{
    static const std::vector<Step> sequence = {
        { { { 0, 0, 0 }, { 0, 0, 0 }, { 0, 255, 0 } }, SEQUENCE_MS },   // 3번 초록
        { { { 0, 0, 0 }, { 255, 255, 0 }, { 0, 0, 0 } }, SEQUENCE_MS }, // 2번 노랑
        { { { 255, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, SEQUENCE_MS },   // 1번 빨강
        { { { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } }, 0 }                // 소등
    };
    playSequence(sequence);
}
