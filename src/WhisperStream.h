#ifndef WHISPER_STREAM_H
#define WHISPER_STREAM_H

#include "common-sdl.h"
#include "common.h"
#include "whisper.h"

#include <chrono>
#include <string>
#include <vector>
#include <functional>
#include <atomic>
#include <condition_variable>
#include <mutex>

/**
 * @brief Whisper STT 스트리밍 처리를 위한 설정 구조체
 */
struct WhisperStreamParams {
    int32_t n_threads = 4;                    // 처리에 사용할 스레드 수 (기본: 4)
    int32_t step_ms    = 3000;
    int32_t length_ms  = 10000;
    int32_t keep_ms    = 200;
    int32_t capture_id = -1;
    int32_t max_tokens = 32;
    int32_t audio_ctx  = 0;
    int32_t beam_size  = -1;
    
    bool flash_attn    = false;
    // VAD (Voice Activity Detection) 관련 설정 - 향후 사용을 위해 주석 처리
    // float   vad_thold = 0.6f;                 // 음성 활동 감지 임계값 (0.0-1.0, 기본: 0.6)
    // float   freq_thold = 100.0f;              // 고주파 필터 차단 주파수 (Hz, 기본: 100Hz)
    // int32_t vad_last_ms = 500;                // 마지막 구간 크기(ms) - 300~600 권장
    // int32_t vad_ignore_ms = 2000;             // 시작 후 true 무시 시간(ms)
    // int32_t vad_silence_needed_ms = 800;      // 종료 확정 연속 침묵 시간(ms)
    // int32_t vad_min_utt_ms = 800;             // 최소 발화 길이(ms)
    // int32_t vad_chunk_window_ms = 2000;       // VAD 판단용 윈도우(ms)
    // int32_t vad_check_interval_ms = 100;      // 검사 주기 힌트(ms)
    // bool    vad_verbose = false;              // VAD 상세 로그 출력

    bool translate     = false;
    bool no_fallback   = false;
    bool print_special = false;
    bool no_context    = true;
    bool print_timestamps = true;             // 타임스탬프 출력 여부 (기본: 출력)
    bool tinydiarize   = false;
    bool save_audio    = false; // save audio to wav file
    bool use_gpu       = false;
    
    std::string language = "ko";              // 인식할 언어 (기본: "ko", 영어는 "en")
    std::string model = "models/ggml-base-q8_0.bin"; // 모델 파일 경로 (기본: 다국어 모델)
    std::string file_name_out;
};

/**
 * @brief 인식 결과를 담는 구조체
 */
struct TranscriptionResult {
    std::string text;           // 인식된 텍스트
    int64_t start_time;         // 시작 시간 (whisper 타임스탬프 형식)
    int64_t end_time;           // 종료 시간 (whisper 타임스탬프 형식)
    bool has_timestamp;         // 타임스탬프 정보 유무
};

/**
 * @brief Whisper 스트리밍 STT 클래스
 * 
 * 이 클래스는 Whisper 모델을 사용하여 실시간 음성 인식을 수행합니다.
 * VAD(Voice Activity Detection)를 통해 음성 활동을 감지하고 자동으로 인식을 시작/종료합니다.
 */
class WhisperStream {
public:
    /**
     * @brief 인식 결과 콜백 함수 타입
     * 
     * @param results 인식 결과 벡터
     */
    using TranscriptionCallback = std::function<void(const std::vector<TranscriptionResult>& results)>;

    /**
     * @brief 생성자
     * 
     * @param params Whisper 스트림 설정
     */
    WhisperStream(const WhisperStreamParams& params = WhisperStreamParams());

    /**
     * @brief 소멸자
     */
    ~WhisperStream();

    /**
     * @brief Whisper 스트림 초기화
     * 
     * @return true 초기화 성공
     * @return false 초기화 실패
     */
    bool initialize();

    /**
     * @brief 녹음 및 STT 수행 (동기 메서드)
     * 
     * 이 메서드는 blocking 방식으로 동작합니다.
     * 녹음 시작 → VAD 스레드 자동 실행 → 종료 신호 대기 → STT 수행 → 결과 반환
     * 
     * @return std::string 인식된 텍스트 (취소 시 빈 문자열)
     */
    std::string recordAndTranscribe();

    /**
     * @brief 녹음 정상 종료 (STT 수행됨)
     * 
     * 다른 스레드에서 호출 가능
     */
    void stopRecording();

    /**
     * @brief 녹음 취소 (STT 스킵)
     * 
     * 다른 스레드에서 호출 가능
     */
    void cancelRecording();

    /**
     * @brief 인식 결과 콜백 설정
     * 
     * @param callback 인식 결과를 받을 콜백 함수
     */
    void setTranscriptionCallback(const TranscriptionCallback& callback);

    /**
     * @brief 수동으로 현재 오디오 버퍼에 대해 인식 수행
     * 
     * @return true 인식 성공
     * @return false 인식 실패
     */
    bool transcribeNow();

    /**
     * @brief 초기화 상태 확인
     * 
     * @return true 초기화됨
     * @return false 초기화되지 않음
     */
    bool isInitialized() const { return is_initialized_; }

    /**
     * @brief 녹음 상태 확인
     * 
     * @return true 녹음 중
     * @return false 중지됨
     */
    bool isRecording() const { return is_recording_; }

    /**
     * @brief 현재 설정 출력
     */
    void printConfig() const;

    /**
     * @brief timestamp를 문자열로 변환하는 정적 함수
     * 
     * @param t whisper 타임스탬프 값
     * @param comma 쉼표 사용 여부 (기본: false, 점 사용)
     * @return std::string 변환된 타임스탬프 문자열 (예: "01:23.456")
     */
    static std::string timestampToString(int64_t t, bool comma = false);

private:
    // 녹음 중지 이유
    enum class StopReason { None, Normal, Cancelled };

    WhisperStreamParams params_;
    struct whisper_context* ctx_;
    audio_async* audio_;
    std::vector<float> pcmf32_;
    bool is_initialized_;
    std::atomic<bool> is_recording_;
    std::thread vad_thread_;
    
    TranscriptionCallback transcription_callback_;
    
    // 동기화를 위한 멤버
    std::atomic<StopReason> stop_reason_;
    std::condition_variable stop_condition_;
    std::mutex stop_mutex_;

    /**
     * @brief 오디오 데이터를 텍스트로 변환
     * 
     * @return std::string 인식된 텍스트 (실패 시 빈 문자열)
     */
    std::string transcribeAudio();

    /**
     * @brief VAD 스레드 함수 (타이머 기반, 향후 실제 VAD로 교체 예정)
     */
    void vadThreadFunc();

    /**
     * @brief 리소스 정리
     */
    void cleanup();
};

#endif // WHISPER_STREAM_H
