// GPIO 버튼을 사용한 Whisper STT 시스템
// 버튼을 눌러 STT를 시작하고 VAD로 자동 종료
//
#include "VoiceInputService.h"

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

// 전역 종료 플래그
std::atomic<bool> g_running(true);

// 시그널 핸들러
void signal_handler(int) {
    g_running = false;
    LOG("\n프로그램 종료 신호 수신...");
}

// 명령행 파라미터 파싱 함수
bool parse_arguments(int argc, char** argv, WhisperStreamParams& params) {
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        
        if (arg == "-h" || arg == "--help") {
            printf("사용법: %s [옵션]\n", argv[0]);
            printf("\n옵션:\n");
            printf("  -h, --help          이 도움말 출력\n");
            printf("  -m MODEL            모델 파일 경로 (기본: models/ggml-base.bin)\n");
            printf("  -l LANG             언어 설정 (기본: ko, 영어: en)\n");
            printf("  --translate         영어로 번역\n");
            printf("  --no-timestamps     타임스탬프 출력 안함\n");
            printf("  -vth N              VAD 임계값 설정 (기본: 0.6)\n");
            printf("  -fth N              고주파 필터 차단 주파수 (기본: 100.0)\n");
            printf("\n사용 방법:\n");
            printf("  - GPIO17에 연결된 버튼을 눌러 음성 인식 시작\n");
            printf("  - VAD가 음성 종료를 감지하면 자동으로 인식 결과 출력\n");
            printf("  - 버튼을 1초 이상 누르면 프로그램 종료\n");
            printf("\n예시:\n");
            printf("  %s                                    # 기본 설정 (한국어)\n", argv[0]);
            printf("  %s -l en -m models/ggml-base.en.bin    # 영어 모델로 실행\n", argv[0]);
            return false;
        }
        else if (arg == "-m" && i + 1 < argc) {
            params.model = argv[++i];
        }
        else if (arg == "-l" && i + 1 < argc) {
            params.language = argv[++i];
        }
        else if (arg == "--translate") {
            params.translate = true;
        }
        else if (arg == "--no-timestamps") {
            params.print_timestamps = false;
        }
        // else if (arg == "-vth" && i + 1 < argc) {
        //     params.vad_thold = std::stof(argv[++i]);
        // }
        // else if (arg == "-fth" && i + 1 < argc) {
        //     params.freq_thold = std::stof(argv[++i]);
        // }
        else {
            fprintf(stderr, "오류: 알 수 없는 인수: %s\n", arg.c_str());
            fprintf(stderr, "도움말을 보려면 %s --help 를 실행하세요\n", argv[0]);
            return false;
        }
    }
    return true;
}

int main(int argc, char** argv) {
    WhisperStreamParams params;
    
    // 시그널 핸들러 등록
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    
    // 명령행 파라미터 파싱
    if (!parse_arguments(argc, argv, params)) {
        return 0;  // 도움말 출력 후 정상 종료
    }
    
    // VoiceInputService 시스템 생성 및 초기화
    VoiceInputService stt_system(params);
    
    if (!stt_system.initialize()) {
        ERROR("VoiceInputService 시스템 초기화 실패");
        return 1;
    }
    
    // 시스템 시작
    stt_system.start();
    
    // 메인 루프 (종료 신호가 올 때까지 대기)
    while (g_running) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    
    // 시스템 중지
    stt_system.stop();
    
    LOG("프로그램을 종료합니다.");
    return 0;
}
