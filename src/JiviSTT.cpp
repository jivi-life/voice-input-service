// 간소화된 스트리밍 whisper.cpp STT 예제
// VAD를 사용하여 음성 활동 감지 후 자동으로 인식 시작/종료
//
#include "common-sdl.h"
#include "common.h"
#include "whisper.h"

#include <chrono>
#include <cstdio>
#include <string>
#include <thread>
#include <vector>
#include <iostream>
#include <sstream>
#include <iomanip>

// timestamp를 문자열로 변환하는 함수 (6000 -> 01:00.000)
std::string to_timestamp(int64_t t, bool comma = false) {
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

// 기본 설정 구조체
struct stt_params {
    // 스레드 관련 설정
    int32_t n_threads = 4;                    // 처리에 사용할 스레드 수 (기본: 4)
    
    // 오디오 처리 관련 설정
    int32_t length_ms = 5000;                 // 오디오 버퍼 길이 (밀리초, 기본: 5초)
    int32_t capture_id = -1;                  // 오디오 캡처 장치 ID (-1: 기본 장치)
    
    // VAD (Voice Activity Detection) 관련 설정
    float vad_thold = 0.6f;                   // 음성 활동 감지 임계값 (0.0-1.0, 기본: 0.6)
    float freq_thold = 100.0f;                // 고주파 필터 차단 주파수 (Hz, 기본: 100Hz)
    
    // Whisper 모델 관련 설정
    bool use_gpu = true;                      // GPU 사용 여부 (기본: true)
    bool translate = false;                   // 영어로 번역 여부 (기본: false)
    bool print_timestamps = true;             // 타임스탬프 출력 여부 (기본: true)
    
    std::string language = "ko";              // 인식할 언어 (기본: "ko", 영어는 "en")
    std::string model = "models/ggml-base.bin"; // 모델 파일 경로 (기본: 다국어 모델)
};

class SimpleStreamingSTT {
private:
    stt_params params;
    struct whisper_context* ctx;
    audio_async* audio;
    std::vector<float> pcmf32;
    bool is_initialized;
    bool is_listening;

public:
    SimpleStreamingSTT(const stt_params& p = stt_params()) 
        : params(p), ctx(nullptr), audio(nullptr), is_initialized(false), is_listening(false) {}
    
    ~SimpleStreamingSTT() {
        cleanup();
    }
    
    // 초기화 함수
    bool initialize() {
        printf("STT 시스템 초기화 중...\n");
        
        // GGML 백엔드 로드
        ggml_backend_load_all();
        
        // 언어 유효성 검사
        if (params.language != "auto" && whisper_lang_id(params.language.c_str()) == -1) {
            fprintf(stderr, "오류: 알 수 없는 언어 '%s'\n", params.language.c_str());
            return false;
        }
        
        // Whisper 컨텍스트 초기화
        struct whisper_context_params cparams = whisper_context_default_params();
        cparams.use_gpu = params.use_gpu;
        
        ctx = whisper_init_from_file_with_params(params.model.c_str(), cparams);
        if (ctx == nullptr) {
            fprintf(stderr, "오류: Whisper 컨텍스트 초기화 실패\n");
            return false;
        }
        
        // 오디오 초기화
        audio = new audio_async(params.length_ms);
        if (!audio->init(params.capture_id, WHISPER_SAMPLE_RATE)) {
            fprintf(stderr, "오류: 오디오 초기화 실패\n");
            return false;
        }
        
        // 오디오 버퍼 크기 설정 (5초분)
        const int n_samples = (1e-3 * params.length_ms) * WHISPER_SAMPLE_RATE;
        pcmf32.resize(n_samples, 0.0f);
        
        is_initialized = true;
        printf("STT 시스템 초기화 완료\n");
        printf("모델: %s\n", params.model.c_str());
        printf("언어: %s\n", params.language.c_str());
        printf("GPU 사용: %s\n", params.use_gpu ? "예" : "아니오");
        printf("VAD 임계값: %.2f\n", params.vad_thold);
        
        return true;
    }
    
    // 음성 인식 시작
    bool start_listening() {
        if (!is_initialized) {
            fprintf(stderr, "오류: 시스템이 초기화되지 않았습니다\n");
            return false;
        }
        
        if (is_listening) {
            printf("이미 듣기 모드가 활성화되어 있습니다\n");
            return true;
        }
        
        if (!audio->resume()) {
            fprintf(stderr, "오류: 오디오 캡처 시작 실패\n");
            return false;
        }
        
        is_listening = true;
        printf("\n=== 음성 인식 시작 ===\n");
        printf("말씀하세요... (Ctrl+C로 종료)\n\n");
        
        return true;
    }
    
    // 음성 인식 중지
    void stop_listening() {
        if (!is_listening) return;
        
        if (audio) {
            audio->pause();
        }
        
        is_listening = false;
        printf("\n=== 음성 인식 중지 ===\n");
    }
    
    // 메인 처리 루프
    void run() {
        if (!start_listening()) {
            return;
        }
        
        auto last_detection_time = std::chrono::high_resolution_clock::now();
        
        while (is_listening) {
            // Ctrl+C 체크
            if (!sdl_poll_events()) {
                break;
            }
            
            // 100ms 대기
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            
            // 현재 시간 체크 (최소 2초 간격으로 VAD 체크)
            auto current_time = std::chrono::high_resolution_clock::now();
            auto time_diff = std::chrono::duration_cast<std::chrono::milliseconds>(
                current_time - last_detection_time).count();
            
            if (time_diff < 2000) {
                continue;
            }
            
            // 2초분 오디오 데이터 가져오기
            std::vector<float> audio_chunk;
            audio->get(2000, audio_chunk);
            
            // VAD로 음성 활동 감지
            if (vad_simple(audio_chunk, WHISPER_SAMPLE_RATE, 1000, 
                          params.vad_thold, params.freq_thold, false)) {
                
                printf("음성 감지됨! 처리 중...\n");
                
                // 전체 오디오 버퍼 가져오기
                audio->get(params.length_ms, pcmf32);
                
                // 음성 인식 실행
                if (transcribe_audio()) {
                    last_detection_time = current_time;
                }
            }
        }
        
        stop_listening();
    }
    
private:
    // 오디오 데이터를 텍스트로 변환
    bool transcribe_audio() {
        if (pcmf32.empty()) {
            return false;
        }
        
        // Whisper 파라미터 설정
        whisper_full_params wparams = whisper_full_default_params(WHISPER_SAMPLING_GREEDY);
        
        wparams.print_progress = false;           // 진행률 출력 안함
        wparams.print_special = false;            // 특수 토큰 출력 안함  
        wparams.print_realtime = false;           // 실시간 출력 안함
        wparams.print_timestamps = params.print_timestamps; // 타임스탬프 출력 설정
        wparams.translate = params.translate;     // 번역 설정
        wparams.single_segment = true;            // 단일 세그먼트 모드
        wparams.max_tokens = 0;                   // 최대 토큰 수 제한 없음
        wparams.language = params.language.c_str(); // 언어 설정
        wparams.n_threads = params.n_threads;     // 스레드 수
        
        wparams.no_context = true;                // 컨텍스트 사용 안함 (각 인식이 독립적)
        wparams.temperature_inc = 0.0f;           // 온도 증가 없음 (fallback 없음)
        
        // Whisper 실행
        if (whisper_full(ctx, wparams, pcmf32.data(), pcmf32.size()) != 0) {
            fprintf(stderr, "오류: 음성 인식 실패\n");
            return false;
        }
        
        // 결과 출력
        const int n_segments = whisper_full_n_segments(ctx);
        if (n_segments > 0) {
            printf("--- 인식 결과 ---\n");
            
            for (int i = 0; i < n_segments; ++i) {
                const char* text = whisper_full_get_segment_text(ctx, i);
                
                if (params.print_timestamps) {
                    const int64_t t0 = whisper_full_get_segment_t0(ctx, i);
                    const int64_t t1 = whisper_full_get_segment_t1(ctx, i);
                    
                    printf("[%s --> %s] %s\n", 
                           to_timestamp(t0, false).c_str(),
                           to_timestamp(t1, false).c_str(),
                           text);
                } else {
                    printf("%s\n", text);
                }
            }
            printf("----------------\n\n");
        }
        
        return true;
    }
    
    // 정리 함수
    void cleanup() {
        stop_listening();
        
        if (audio) {
            delete audio;
            audio = nullptr;
        }
        
        if (ctx) {
            whisper_free(ctx);
            ctx = nullptr;
        }
        
        is_initialized = false;
    }
};

// 명령행 파라미터 파싱 함수
bool parse_arguments(int argc, char** argv, stt_params& params) {
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        
        if (arg == "-h" || arg == "--help") {
            printf("사용법: %s [옵션]\n", argv[0]);
            printf("\n옵션:\n");
            printf("  -h, --help          이 도움말 출력\n");
            printf("  -m MODEL            모델 파일 경로 (기본: models/ggml-base.bin)\n");
            printf("  -l LANG             언어 설정 (기본: ko, 영어: en)\n");
            printf("  --no-gpu            GPU 사용 안함\n");
            printf("  --translate         영어로 번역\n");
            printf("  --no-timestamps     타임스탬프 출력 안함\n");
            printf("  -vth N              VAD 임계값 설정 (기본: 0.6)\n");
            printf("  -fth N              고주파 필터 차단 주파수 (기본: 100.0)\n");
            printf("\n예시:\n");
            printf("  %s                                    # 기본 설정 (한국어)\n", argv[0]);
            printf("  %s -l en -m models/ggml-base.en.bin    # 영어 모델로 실행\n", argv[0]);
            printf("  %s -m models/ggml-large.bin --no-gpu   # 대형 모델, CPU만 사용\n", argv[0]);
            return false;
        }
        else if (arg == "-m" && i + 1 < argc) {
            params.model = argv[++i];
        }
        else if (arg == "-l" && i + 1 < argc) {
            params.language = argv[++i];
        }
        else if (arg == "--no-gpu") {
            params.use_gpu = false;
        }
        else if (arg == "--translate") {
            params.translate = true;
        }
        else if (arg == "--no-timestamps") {
            params.print_timestamps = false;
        }
        else if (arg == "-vth" && i + 1 < argc) {
            params.vad_thold = std::stof(argv[++i]);
        }
        else if (arg == "-fth" && i + 1 < argc) {
            params.freq_thold = std::stof(argv[++i]);
        }
        else {
            fprintf(stderr, "오류: 알 수 없는 인수: %s\n", arg.c_str());
            fprintf(stderr, "도움말을 보려면 %s --help 를 실행하세요\n", argv[0]);
            return false;
        }
    }
    return true;
}

int main(int argc, char** argv) {
    stt_params params;
    
    // 명령행 파라미터 파싱
    if (!parse_arguments(argc, argv, params)) {
        return 0;  // 도움말 출력 후 정상 종료
    }
    
    SimpleStreamingSTT stt(params);
    
    // STT 시스템 초기화
    if (!stt.initialize()) {
        fprintf(stderr, "STT 시스템 초기화 실패\n");
        return 1;
    }
    
    // 메인 루프 실행
    stt.run();
    
    printf("프로그램을 종료합니다.\n");
    return 0;
}
