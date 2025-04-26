#!/usr/bin/env python3
# -*- coding: utf-8 -*-

"""
컨트롤러 실행 스크립트
"""

from sources.controller.controller_v3 import ControllerV3

def main():
    # 컨트롤러 초기화
    controller = ControllerV3()
    
    # 테스트 명령어 목록
    test_commands = [
        "전체 전원 꺼줘",
        # "거실 조명 켜줘",
        # "거실 조명 꺼줘",
        # "거실 모니터 켜줘",
        # "거실 모니터 꺼줘"
    ]
    
    # 명령어 실행
    for command in test_commands:
        print(f"\n명령어 실행: {command}")
        controller.execute_command(command)

if __name__ == "__main__":
    main() 