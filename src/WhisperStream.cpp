#include "WhisperStream.h"
#include "shared_core/common/util/log.h"
#include <iostream>
#include <sstream>
#include <iomanip>
#include <cstdio>

WhisperStream::WhisperStream(const WhisperStreamParams& params)
    : params_(params)
    , ctx_(nullptr)
    , audio_(nullptr)
    , is_initialized_(false)
    , is_recording_(false)
    , stop_reason_(StopReason::None)
{
}

WhisperStream::~WhisperStream() {
    cleanup();
}

bool WhisperStream::initialize() {
    if (is_initialized_) {
        LOG("WhisperStream이 이미 초기화되었습니다.");
        return true;
    }
    
    // GGML 백엔드 로드
    ggml_backend_load_all();
    
    // 언어 유효성 검사
    if (params_.language != "auto" && whisper_lang_id(params_.language.c_str()) == -1) {
        ERROR("오류: 알 수 없는 언어 '%s'", params_.language.c_str());
        return false;
    }
    
    // Whisper 컨텍스트 초기화
    struct whisper_context_params cparams = whisper_context_default_params();
    cparams.use_gpu = params_.use_gpu;
    cparams.flash_attn = params_.flash_attn;
    
    ctx_ = whisper_init_from_file_with_params(params_.model.c_str(), cparams);
    if (ctx_ == nullptr) {
        ERROR("오류: Whisper 컨텍스트 초기화 실패");
        return false;
    }
    
    // 다국어 모델 체크
    if (!whisper_is_multilingual(ctx_)) {
        if (params_.language != "en" || params_.translate) {
            params_.language = "en";
            params_.translate = false;
            WARN("모델이 다국어를 지원하지 않아 언어를 en으로 고정하고 번역 옵션을 비활성화합니다");
        }
    }
    
    // 오디오 초기화
    audio_ = new audio_async(params_.length_ms);
    if (!audio_->init(params_.capture_id, WHISPER_SAMPLE_RATE)) {
        ERROR("오류: 오디오 초기화 실패");
        cleanup();
        return false;
    }
    
    // 오디오 버퍼 초기화
    const int n_samples = (1e-3 * params_.length_ms) * WHISPER_SAMPLE_RATE;
    pcmf32_.resize(n_samples, 0.0f);
    
    is_initialized_ = true;
    LOG("WhisperStream 초기화 완료");
    printConfig();
    
    return true;
}


void WhisperStream::setTranscriptionCallback(const TranscriptionCallback& callback) {
    transcription_callback_ = callback;
}


bool WhisperStream::transcribeNow() {
    if (!is_initialized_) {
        ERROR("오류: WhisperStream이 초기화되지 않았습니다");
        return false;
    }
    
    // 수동 인식: 현재 버퍼 즉시 처리
    audio_->get(params_.length_ms, pcmf32_);
    std::string result = transcribeAudio();
    
    return !result.empty();
}

void WhisperStream::printConfig() const {
    LOG("=== WhisperStream 설정 ===");
    LOG("모델: %s", params_.model.c_str());
    LOG("언어: %s", params_.language.c_str());
    LOG("GPU 사용: %s", params_.use_gpu ? "예" : "아니오");
    LOG("스레드 수: %d", params_.n_threads);
    LOG("버퍼 길이: %dms", params_.length_ms);
    LOG("타임스탬프 출력: %s", params_.print_timestamps ? "예" : "아니오");
    LOG("번역: %s", params_.translate ? "예" : "아니오");
    LOG("=========================");
}

std::string WhisperStream::timestampToString(int64_t t, bool comma) {
    int64_t msec = t * 10;
    int64_t hr = msec / (1000 * 60 * 60);
    msec = msec - hr * (1000 * 60 * 60);
    int64_t min = msec / (1000 * 60);
    msec = msec - min * (1000 * 60);
    int64_t sec = msec / 1000;
    msec = msec - sec * 1000;

    char buf[32];
    snprintf(buf, sizeof(buf), "%02d:%02d:%02d%c%03d", 
             (int) hr, (int) min, (int) sec, comma ? ',' : '.', (int) msec);
    return std::string(buf);
}

std::string WhisperStream::transcribeAudio() {
    if (pcmf32_.empty()) {
        return "";
    }
    
    // Whisper 파라미터 설정
    whisper_full_params wparams = whisper_full_default_params(
        params_.beam_size > 1 ? WHISPER_SAMPLING_BEAM_SEARCH : WHISPER_SAMPLING_GREEDY);

    wparams.print_progress   = false;
    wparams.print_special    = params_.print_special;
    wparams.print_realtime   = false;
    wparams.print_timestamps = params_.print_timestamps;
    wparams.translate        = params_.translate;
    wparams.single_segment   = true; // 한 세그먼트만 출력
    wparams.max_tokens       = params_.max_tokens;
    wparams.language         = params_.language.c_str();
    wparams.n_threads        = params_.n_threads;
    wparams.beam_search.beam_size = params_.beam_size;

    wparams.audio_ctx        = params_.audio_ctx;
    wparams.tdrz_enable      = params_.tinydiarize;

    // temperature fallback 설정
    wparams.temperature_inc  = params_.no_fallback ? 0.0f : wparams.temperature_inc;
    wparams.no_context       = params_.no_context;

    // Whisper 실행
    if (whisper_full(ctx_, wparams, pcmf32_.data(), pcmf32_.size()) != 0) {
        ERROR("오류: 음성 인식 실패");
        return "";
    }

    // 결과 처리
    std::string combined_text;
    const int n_segments = whisper_full_n_segments(ctx_);
    if (n_segments > 0) {
        std::vector<TranscriptionResult> results;
        
        for (int i = 0; i < n_segments; ++i) {
            const char* text = whisper_full_get_segment_text(ctx_, i);
            
            TranscriptionResult result;
            result.text = text;
            result.has_timestamp = params_.print_timestamps;
            
            if (params_.print_timestamps) {
                result.start_time = whisper_full_get_segment_t0(ctx_, i);
                result.end_time = whisper_full_get_segment_t1(ctx_, i);
            } else {
                result.start_time = 0;
                result.end_time = 0;
            }
            
            results.push_back(result);
            combined_text += text;
        }
        
        // 콜백 호출
        if (transcription_callback_) {
            transcription_callback_(results);
        } else {
            // 기본 출력
            LOG("--- 인식 결과 ---");
            for (const auto& result : results) {
                if (result.has_timestamp) {
                    LOG("[%s --> %s] %s", 
                        timestampToString(result.start_time, false).c_str(),
                        timestampToString(result.end_time, false).c_str(),
                        result.text.c_str());
                } else {
                    LOG("%s", result.text.c_str());
                }
            }
            LOG("----------------");
        }
    }
    
    return combined_text;
}


void WhisperStream::stopRecording() {
    std::lock_guard<std::mutex> lock(stop_mutex_);
    stop_reason_ = StopReason::Normal;
    stop_condition_.notify_one();
}

void WhisperStream::cancelRecording() {
    std::lock_guard<std::mutex> lock(stop_mutex_);
    stop_reason_ = StopReason::Cancelled;
    stop_condition_.notify_one();
}

void WhisperStream::vadThreadFunc() {
    // FOR TEST: 하드코딩된 녹음 시간 (초 단위)
    const int RECORD_DURATION_SEC = 5;
    
    LOG("VAD 스레드 시작: %d초 후 자동 종료", RECORD_DURATION_SEC);
    
    auto start_time = std::chrono::steady_clock::now();
    const int check_interval_ms = 100;
    
    while (is_recording_) {
        auto now = std::chrono::steady_clock::now();
        int elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(now - start_time).count();
        
        // 취소 신호가 오면 즉시 종료
        if (stop_reason_ != StopReason::None) {
            LOG("VAD 스레드: 중지 신호 감지");
            break;
        }
        
        // 지정 시간 경과하면 정상 종료
        if (elapsed_ms >= RECORD_DURATION_SEC * 1000) {
            LOG("VAD 스레드: %d초 경과, 녹음 종료", RECORD_DURATION_SEC);
            stopRecording();
            break;
        }
        
        std::this_thread::sleep_for(std::chrono::milliseconds(check_interval_ms));
    }
    
    LOG("VAD 스레드 종료");
}

std::string WhisperStream::recordAndTranscribe() {
    if (!is_initialized_) {
        ERROR("오류: WhisperStream이 초기화되지 않았습니다");
        return "";
    }
    
    if (is_recording_) {
        ERROR("오류: 이미 녹음 중입니다");
        return "";
    }
    
    LOG("=== 녹음 및 음성 인식 시작 ===");
    
    // 1. 오디오 캡처 시작
    if (!audio_->resume()) {
        ERROR("오류: 오디오 캡처 시작 실패");
        return "";
    }
    
    // 기존 버퍼 클리어
    audio_->clear();
    
    // 2. 상태 초기화
    stop_reason_ = StopReason::None;
    is_recording_ = true;
    
    // 3. VAD 스레드 시작
    vad_thread_ = std::thread([this]() {
        vadThreadFunc();
    });
    
    // 4. 중지 신호 대기 (blocking)
    {
        std::unique_lock<std::mutex> lock(stop_mutex_);
        stop_condition_.wait(lock, [this]() {
            return stop_reason_ != StopReason::None;
        });
    }
    
    // 5. blocking 해제 후 VAD 스레드 종료 처리
    // VAD 스레드에 의한 종료가 아니면 강제 종료
    is_recording_ = false;  // VAD 스레드의 while 루프 종료 신호
    if (vad_thread_.joinable()) {
        vad_thread_.join();
    }
    
    // 6. 중지 이유에 따라 처리
    std::string result;
    if (stop_reason_ == StopReason::Normal) {
        LOG("정상 종료: STT 수행 중...");
        // 전체 오디오 버퍼 가져오기 (pause 전에 가져와야 함!)
        audio_->get(params_.length_ms, pcmf32_);
        if (!pcmf32_.empty()) {
            result = transcribeAudio();
        } else {
            WARN("경고: 오디오 버퍼가 비어있습니다");
        }
    } else if (stop_reason_ == StopReason::Cancelled) {
        LOG("녹음 취소됨: STT 스킵");
    }
    
    // 7. 오디오 캡처 중지
    if (audio_) {
        audio_->pause();
    }
    
    LOG("=== 녹음 및 음성 인식 완료 ===");
    
    return result;
}

void WhisperStream::cleanup() {
    // 녹음 중이면 취소
    if (is_recording_) {
        cancelRecording();
        if (vad_thread_.joinable()) {
            vad_thread_.join();
        }
    }
    
    if (audio_) {
        delete audio_;
        audio_ = nullptr;
    }
    
    if (ctx_) {
        whisper_free(ctx_);
        ctx_ = nullptr;
    }
    
    is_initialized_ = false;
}