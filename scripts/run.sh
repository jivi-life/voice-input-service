#!/bin/bash

# VoiceInputService 실행 스크립트
#
# 사용법: ./scripts/run.sh [옵션]
# 옵션은 JiviSTT에 그대로 전달됩니다.

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"
EXECUTABLE="$PROJECT_ROOT/build/VoiceInputService"

if [ ! -f "$EXECUTABLE" ]; then
    echo "[ERROR] 실행 파일이 없습니다. ./scripts/build.sh 를 먼저 실행하세요."
    exit 1
fi

cd "$PROJECT_ROOT"
exec "$EXECUTABLE" "$@"