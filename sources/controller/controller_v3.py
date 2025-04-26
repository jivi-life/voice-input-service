#!/usr/bin/env python3
# -*- coding: utf-8 -*-

"""
컨트롤러 V3
- 모든 도구 타입 지원
- 로컬 실행 지원
- 클린 코드와 높은 가독성
"""

import json
from typing import Dict, List, Optional, Tuple, Any
from dataclasses import dataclass
from enum import Enum
import os
import subprocess
import logging

# 로깅 설정
logging.basicConfig(
    level=logging.INFO,
    format='%(asctime)s - %(name)s - %(levelname)s - %(message)s'
)
logger = logging.getLogger(__name__)

class ActionType(Enum):
    """도구의 동작 타입을 정의하는 열거형"""
    ON = "on"
    OFF = "off"
    UP = "up"
    DOWN = "down"
    OPEN = "open"
    CLOSE = "close"

@dataclass
class Location:
    """위치 정보를 저장하는 데이터 클래스"""
    name: str
    synonyms: List[str]
    description: str

@dataclass
class Tool:
    """도구 정보를 저장하는 데이터 클래스"""
    name: str
    synonyms: List[str]
    actions: Dict[ActionType, str]
    description: str
    command_template: Optional[str] = None

@dataclass
class InstalledTool:
    """설치된 도구 정보를 저장하는 데이터 클래스"""
    tool_name: str
    location: str
    device_id: str
    command_args: Optional[Dict[str, Any]] = None

class ControllerV3:
    """
    도구 제어를 위한 컨트롤러 클래스
    """
    
    def __init__(self, 
                 tools_config_path: str = "sources/controller/config/tools_config.json",
                 actions_config_path: str = "sources/controller/config/actions_config.json",
                 locations_config_path: str = "sources/controller/config/locations_config.json",
                 installed_tools_config_path: str = "sources/controller/config/installed_tools_config.json"):
        """
        컨트롤러 초기화
        
        Args:
            tools_config_path: 도구 설정 파일 경로
            actions_config_path: 동작 설정 파일 경로
            locations_config_path: 위치 설정 파일 경로
            installed_tools_config_path: 설치된 도구 설정 파일 경로
        """
        self.tools: Dict[str, Tool] = {}
        self.actions_config: Dict[str, Dict[str, List[str]]] = {}
        self.locations: Dict[str, Location] = {}
        self.installed_tools: List[InstalledTool] = []
        
        self.load_configs(tools_config_path, actions_config_path, 
                         locations_config_path, installed_tools_config_path)
        
    def load_configs(self, tools_config_path: str, actions_config_path: str, 
                    locations_config_path: str, installed_tools_config_path: str) -> None:
        """
        모든 설정 파일을 로드합니다.
        
        Args:
            tools_config_path: 도구 설정 파일 경로
            actions_config_path: 동작 설정 파일 경로
            locations_config_path: 위치 설정 파일 경로
            installed_tools_config_path: 설치된 도구 설정 파일 경로
        """
        self._load_locations(locations_config_path)
        self._load_tools(tools_config_path)
        self._load_actions(actions_config_path)
        self._load_installed_tools(installed_tools_config_path)
        
    def _load_locations(self, config_path: str) -> None:
        """위치 설정을 로드합니다."""
        try:
            with open(config_path, 'r', encoding='utf-8') as f:
                locations_config = json.load(f)
                for loc_config in locations_config['locations']:
                    location = Location(
                        name=loc_config['name'],
                        synonyms=loc_config['synonyms'],
                        description=loc_config['description']
                    )
                    self.locations[location.name] = location
        except FileNotFoundError:
            logger.warning(f"위치 설정 파일을 찾을 수 없습니다: {config_path}")
            
    def _load_tools(self, config_path: str) -> None:
        """도구 설정을 로드합니다."""
        try:
            with open(config_path, 'r', encoding='utf-8') as f:
                tools_config = json.load(f)
                
            for tool_config in tools_config:
                actions = {}
                for action_str, action_desc in tool_config['actions'].items():
                    actions[ActionType(action_str)] = action_desc
                
                tool = Tool(
                    name=tool_config['name'],
                    synonyms=tool_config['synonyms'],
                    actions=actions,
                    description=tool_config['description'],
                    command_template=tool_config.get('command_template')
                )
                self.tools[tool.name] = tool
        except FileNotFoundError:
            logger.warning(f"도구 설정 파일을 찾을 수 없습니다: {config_path}")
            self._create_default_config()
            
    def _load_actions(self, config_path: str) -> None:
        """동작 설정을 로드합니다."""
        try:
            with open(config_path, 'r', encoding='utf-8') as f:
                self.actions_config = json.load(f)
        except FileNotFoundError:
            logger.warning(f"동작 설정 파일을 찾을 수 없습니다: {config_path}")
            
    def _load_installed_tools(self, config_path: str) -> None:
        """설치된 도구 설정을 로드합니다."""
        try:
            with open(config_path, 'r', encoding='utf-8') as f:
                installed_config = json.load(f)
                for tool_config in installed_config['installed_tools']:
                    installed_tool = InstalledTool(
                        tool_name=tool_config['tool_name'],
                        location=tool_config['location'],
                        device_id=tool_config['device_id'],
                        command_args=tool_config.get('command_args')
                    )
                    self.installed_tools.append(installed_tool)
        except FileNotFoundError:
            logger.warning(f"설치된 도구 설정 파일을 찾을 수 없습니다: {config_path}")
            
    def _create_default_config(self) -> None:
        """기본 도구 설정을 생성합니다."""
        default_tools = [
            {
                "name": "monitor",
                "synonyms": ["모니터", "화면", "디스플레이"],
                "actions": {
                    "on": "turn_on_monitor",
                    "off": "turn_off_monitor"
                },
                "description": "모니터를 제어합니다.",
                "command_template": "xset dpms force {state}"
            },
            {
                "name": "light",
                "synonyms": ["조명", "불", "라이트"],
                "actions": {
                    "on": "turn_on_light",
                    "off": "turn_off_light"
                },
                "description": "조명을 제어합니다.",
                "command_template": "dbus-send --session --print-reply --dest=com.jibi.DeviceManager /com/jibi/DeviceManager com.jibi.DeviceManager.Method.RequestSetDevice string:'{device_id}' string:'{{\"state\":\"{state}\"}}'"
            }
        ]
        
        # config 디렉토리가 없으면 생성
        os.makedirs("sources/controller/config", exist_ok=True)
        
        with open("sources/controller/config/tools_config.json", 'w', encoding='utf-8') as f:
            json.dump(default_tools, f, ensure_ascii=False, indent=2)
            
        self._load_tools("sources/controller/config/tools_config.json")
    
    def find_location(self, command: str) -> Optional[Location]:
        """
        명령어에서 위치 정보를 찾습니다.
        
        Args:
            command: 입력된 명령어
            
        Returns:
            찾은 위치 정보 또는 None
        """
        command = command.lower().strip()
        
        for location in self.locations.values():
            if any(synonym in command for synonym in location.synonyms):
                logger.info(f"위치를 찾았습니다: {location.name}")
                return location
                
        logger.warning("위치를 찾을 수 없습니다.")
        return None
    
    def find_tool_and_action(self, command: str) -> Optional[Tuple[Tool, Location, ActionType]]:
        """
        명령어에서 도구, 위치, 동작을 찾습니다.
        
        Args:
            command: 입력된 명령어
            
        Returns:
            (도구, 위치, 동작) 튜플 또는 None
        """
        command = command.lower().strip()
        logger.info(f"입력된 명령어: {command}")
        
        location = self.find_location(command)
        
        found_tool = None
        found_location = None
        
        for tool in self.tools.values():
            if any(synonym in command for synonym in tool.synonyms):
                if location:
                    if any(installed.tool_name == tool.name and installed.location == location.name 
                          for installed in self.installed_tools):
                        found_tool = tool
                        found_location = location
                        logger.info(f"도구를 찾았습니다: {tool.name} (위치: {location.name})")
                        break
                else:
                    if self.get_tool_locations_count(tool.name) == 1:
                        result = self.find_single_installed_tool(tool.name)
                        if result:
                            found_tool, found_location = result
                            logger.info(f"도구를 찾았습니다: {tool.name} (위치: {found_location.name} - 단일 설치)")
                            break
                
        if not found_tool:
            if location:
                logger.warning("해당 위치에서 사용 가능한 도구를 찾을 수 없습니다.")
            else:
                logger.warning("도구를 찾을 수 없거나 위치가 필요합니다.")
            return None
            
        found_action = None
        for action_type in ActionType:
            action_str = action_type.value
            if action_str in self.actions_config:
                synonyms = self.actions_config[action_str]["synonyms"]
                if any(synonym in command for synonym in synonyms):
                    found_action = action_type
                    logger.info(f"동작을 찾았습니다: {action_type.value}")
                    break
                
        if not found_action:
            logger.warning("동작을 찾을 수 없습니다.")
            return None
            
        return found_tool, found_location, found_action
    
    def execute_command(self, command: str) -> bool:
        """
        명령어를 실행합니다.
        
        Args:
            command: 실행할 명령어
            
        Returns:
            실행 성공 여부
        """
        result = self.find_tool_and_action(command)
        if not result:
            logger.error(f"명령어를 이해할 수 없습니다: {command}")
            return False
            
        tool, location, action = result
        if action not in tool.actions:
            logger.error(f"{location.name}의 {tool.name}에 대해 {action.value} 동작을 수행할 수 없습니다.")
            return False
            
        installed_tool = next(installed for installed in self.installed_tools 
                            if installed.tool_name == tool.name and installed.location == location.name)
        
        try:
            if tool.name == "power":
                # 전원 제어
                state = "ON" if action == ActionType.ON else "OFF"
                command_to_execute = f"dbus-send --session --print-reply --dest=com.jibi.DeviceManager /com/jibi/DeviceManager com.jibi.DeviceManager.Method.RequestSetDevice string:'{installed_tool.device_id}' string:'{{\"state\":\"{state}\"}}'"
                
            elif tool.name == "monitor":
                # 모니터 제어
                state = "on" if action == ActionType.ON else "off"
                command_to_execute = f"xset dpms force {state}"
                
            elif tool.name == "light":
                # 조명 제어
                state = "ON" if action == ActionType.ON else "OFF"
                command_to_execute = f"dbus-send --session --print-reply --dest=com.jibi.DeviceManager /com/jibi/DeviceManager com.jibi.DeviceManager.Method.RequestSetDevice string:'{installed_tool.device_id}' string:'{{\"state\":\"{state}\"}}'"
                
            elif tool.name == "air_conditioner":
                # 에어컨 제어
                if action in [ActionType.ON, ActionType.OFF]:
                    state = "ON" if action == ActionType.ON else "OFF"
                    command_to_execute = f"dbus-send --session --print-reply --dest=com.jibi.DeviceManager /com/jibi/DeviceManager com.jibi.DeviceManager.Method.RequestSetDevice string:'{installed_tool.device_id}' string:'{{\"state\":\"{state}\"}}'"
                elif action in [ActionType.UP, ActionType.DOWN]:
                    direction = "up" if action == ActionType.UP else "down"
                    command_to_execute = f"dbus-send --session --print-reply --dest=com.jibi.DeviceManager /com/jibi/DeviceManager com.jibi.DeviceManager.Method.RequestSetDevice string:'{installed_tool.device_id}' string:'{{\"temperature\":\"{direction}\"}}'"
                else:
                    logger.error(f"지원하지 않는 에어컨 동작입니다: {action.value}")
                    return False
                    
            elif tool.name == "curtain":
                # 커튼 제어
                state = "OPEN" if action == ActionType.OPEN else "CLOSE"
                command_to_execute = f"dbus-send --session --print-reply --dest=com.jibi.DeviceManager /com/jibi/DeviceManager com.jibi.DeviceManager.Method.RequestSetDevice string:'{installed_tool.device_id}' string:'{{\"state\":\"{state}\"}}'"
                
            else:
                logger.error(f"지원하지 않는 도구 타입입니다: {tool.name}")
                return False
            
            logger.info(f"실행할 명령어: {command_to_execute}")
            result = subprocess.run(command_to_execute, shell=True, capture_output=True, text=True)
            
            if result.returncode == 0:
                logger.info(f"명령어 실행 성공: {result.stdout}")
                return True
            else:
                logger.error(f"명령어 실행 실패: {result.stderr}")
                return False
                
        except Exception as e:
            logger.error(f"명령어 실행 중 오류 발생: {str(e)}")
            return False

    def get_tool_locations_count(self, tool_name: str) -> int:
        """
        특정 도구가 설치된 위치의 개수를 반환합니다.
        
        Args:
            tool_name: 도구 이름
            
        Returns:
            설치된 위치의 개수
        """
        return sum(1 for tool in self.installed_tools if tool.tool_name == tool_name)

    def find_single_installed_tool(self, tool_name: str) -> Optional[Tuple[Tool, Location]]:
        """
        단일 설치된 도구와 위치 정보를 찾습니다.
        
        Args:
            tool_name: 도구 이름
            
        Returns:
            (도구, 위치) 튜플 또는 None
        """
        installed = next((tool for tool in self.installed_tools if tool.tool_name == tool_name), None)
        if not installed:
            return None
            
        tool = self.tools.get(tool_name)
        location = self.locations.get(installed.location)
        if not tool or not location:
            return None
            
        return tool, location 