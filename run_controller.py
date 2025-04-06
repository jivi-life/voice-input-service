#!/usr/bin/env python3
# -*- coding: utf-8 -*-

"""
컨트롤러 실행 스크립트
"""

from sources.controller.controller_v2 import ControllerV2

if __name__ == "__main__":
    controller = ControllerV2()
    
    # 테스트 명령어
    test_commands = [
        "전체 전원 꺼줘"
        # ,
        # "안방에 있는 모니터 꺼줘",
        # "거실에 있는 모니터 켜주세요",
        # "거실에 있는 디스플레이 켜드릴게요",
        # "안방 조명 켜주시겠어요",
        # "거실 화면 꺼드릴게요",
        # "에어컨 온도 올려줘",
        # "잘못된 명령어"
    ]
    
    for command in test_commands:
        print(f"\n명령어: {command}")
        controller.execute_command(command) 