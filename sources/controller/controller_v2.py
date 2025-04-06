import json
from typing import Dict, List, Optional, Tuple
from dataclasses import dataclass
from enum import Enum
import os
import subprocess
import shutil
from sources.controller.ssh_executor import SSHExecutor


class ActionType(Enum):
    ON = "on"
    OFF = "off"
    UP = "up"
    DOWN = "down"
    OPEN = "open"
    CLOSE = "close"

@dataclass
class Location:
    name: str
    synonyms: List[str]
    description: str

@dataclass
class Tool:
    name: str
    synonyms: List[str]
    actions: Dict[ActionType, str]
    description: str

@dataclass
class InstalledTool:
    tool_name: str
    location: str
    device_id: str

class ControllerV2:
    def __init__(self, 
                 tools_config_path: str = "sources/controller/config/tools_config.json",
                 actions_config_path: str = "sources/controller/config/actions_config.json",
                 locations_config_path: str = "sources/controller/config/locations_config.json",
                 installed_tools_config_path: str = "sources/controller/config/installed_tools_config.json",
                 ssh_config_path: str = "sources/controller/config/ssh_config.json"):
        self.tools: Dict[str, Tool] = {}
        self.actions_config: Dict[str, Dict[str, List[str]]] = {}
        self.locations: Dict[str, Location] = {}
        self.installed_tools: List[InstalledTool] = []
        self.ssh_executor = None
        self.use_ssh = False
        
        # SSH 설정 로드
        try:
            with open(ssh_config_path, 'r', encoding='utf-8') as f:
                ssh_config = json.load(f)
                self.use_ssh = ssh_config.get('use_ssh', False)
                if self.use_ssh:
                    self.ssh_executor = SSHExecutor(
                        host=ssh_config.get('host', '10.56.130.40'),
                        username=ssh_config.get('username', 'shoney'),
                        password=ssh_config.get('password', '12tkdgjs')
                    )
        except FileNotFoundError:
            print(f"Warning: {ssh_config_path} not found. SSH 기능을 사용할 수 없습니다.")
        
        self.load_configs(tools_config_path, actions_config_path, locations_config_path, installed_tools_config_path)
        
    def load_configs(self, tools_config_path: str, actions_config_path: str, 
                    locations_config_path: str, installed_tools_config_path: str):
        """설정 파일들을 로드합니다."""
        # 위치 설정 로드
        try:
            with open(locations_config_path, 'r', encoding='utf-8') as f:
                locations_config = json.load(f)
                for loc_config in locations_config['locations']:
                    location = Location(
                        name=loc_config['name'],
                        synonyms=loc_config['synonyms'],
                        description=loc_config['description']
                    )
                    self.locations[location.name] = location
        except FileNotFoundError:
            print(f"Warning: {locations_config_path} not found.")
            
        # 도구 설정 로드
        try:
            with open(tools_config_path, 'r', encoding='utf-8') as f:
                tools_config = json.load(f)
                
            for tool_config in tools_config:
                actions = {}
                for action_str, action_desc in tool_config['actions'].items():
                    actions[ActionType(action_str)] = action_desc
                
                tool = Tool(
                    name=tool_config['name'],
                    synonyms=tool_config['synonyms'],
                    actions=actions,
                    description=tool_config['description']
                )
                self.tools[tool.name] = tool
        except FileNotFoundError:
            print(f"Warning: {tools_config_path} not found. Using default configuration.")
            self._create_default_config()
            
        # 행위 설정 로드
        try:
            with open(actions_config_path, 'r', encoding='utf-8') as f:
                self.actions_config = json.load(f)
        except FileNotFoundError:
            print(f"Warning: {actions_config_path} not found.")
            
        # 설치된 도구 설정 로드
        try:
            with open(installed_tools_config_path, 'r', encoding='utf-8') as f:
                installed_config = json.load(f)
                for tool_config in installed_config['installed_tools']:
                    installed_tool = InstalledTool(
                        tool_name=tool_config['tool_name'],
                        location=tool_config['location'],
                        device_id=tool_config['device_id']
                    )
                    self.installed_tools.append(installed_tool)
        except FileNotFoundError:
            print(f"Warning: {installed_tools_config_path} not found.")
            
    def _create_default_config(self):
        """기본 도구 설정을 생성합니다."""
        default_tools = [
            {
                "name": "monitor",
                "synonyms": ["모니터", "화면", "디스플레이"],
                "actions": {
                    "on": "turn_on_monitor",
                    "off": "turn_off_monitor"
                },
                "description": "모니터를 제어합니다."
            },
            {
                "name": "light",
                "synonyms": ["조명", "불", "라이트"],
                "actions": {
                    "on": "turn_on_light",
                    "off": "turn_off_light"
                },
                "description": "조명을 제어합니다."
            }
        ]
        
        # config 디렉토리가 없으면 생성
        os.makedirs("sources/controller/config", exist_ok=True)
        
        with open("sources/controller/config/tools_config.json", 'w', encoding='utf-8') as f:
            json.dump(default_tools, f, ensure_ascii=False, indent=2)
            
        self.load_configs("sources/controller/config/tools_config.json", 
                         "sources/controller/config/actions_config.json", 
                         "sources/controller/config/locations_config.json", 
                         "sources/controller/config/installed_tools_config.json")
    
    def find_location(self, command: str) -> Optional[Location]:
        """명령어에서 위치 정보를 찾습니다."""
        command = command.lower().strip()
        
        for location in self.locations.values():
            if any(synonym in command for synonym in location.synonyms):
                print(f"찾은 위치: {location.name}")
                return location
                
        print("위치를 찾을 수 없습니다.")
        return None
    
    def find_tool_and_action(self, command: str) -> Optional[Tuple[Tool, Location, ActionType]]:
        """명령어에서 도구, 위치, 행위를 찾습니다."""
        # 명령어 전처리
        command = command.lower().strip()
        print(f"입력된 명령어: {command}")
        
        # 위치 찾기
        location = self.find_location(command)
        
        # 도구 찾기
        found_tool = None
        found_location = None
        
        for tool in self.tools.values():
            if any(synonym in command for synonym in tool.synonyms):
                if location:
                    # 위치가 지정된 경우
                    if any(installed.tool_name == tool.name and installed.location == location.name 
                          for installed in self.installed_tools):
                        found_tool = tool
                        found_location = location
                        print(f"찾은 도구: {tool.name} (위치: {location.name})")
                        break
                else:
                    # 위치가 지정되지 않은 경우
                    if self.get_tool_locations_count(tool.name) == 1:
                        result = self.find_single_installed_tool(tool.name)
                        if result:
                            found_tool, found_location = result
                            print(f"찾은 도구: {tool.name} (위치: {found_location.name} - 단일 설치)")
                            break
                
        if not found_tool:
            if location:
                print("해당 위치에서 사용 가능한 도구를 찾을 수 없습니다.")
            else:
                print("도구를 찾을 수 없거나 위치가 필요합니다.")
            return None
            
        # 행위 찾기
        found_action = None
        for action_type in ActionType:
            action_str = action_type.value
            if action_str in self.actions_config:
                synonyms = self.actions_config[action_str]["synonyms"]
                if any(synonym in command for synonym in synonyms):
                    found_action = action_type
                    print(f"찾은 행위: {action_type.value}")
                    break
                
        if not found_action:
            print("행위를 찾을 수 없습니다.")
            return None
            
        return found_tool, found_location, found_action
    
    def execute_command(self, command: str) -> bool:
        """명령어를 실행합니다."""
        result = self.find_tool_and_action(command)
        if not result:
            print(f"명령어를 이해할 수 없습니다: {command}")
            return False
            
        tool, location, action = result
        if action not in tool.actions:
            print(f"{location.name}의 {tool.name}에 대해 {action.value} 행위를 수행할 수 없습니다.")
            return False
            
        # 실제 행위 실행
        installed_tool = next(installed for installed in self.installed_tools 
                            if installed.tool_name == tool.name and installed.location == location.name)
        
        if tool.name == "power":
            # D-Bus 명령어 실행
            state = "ON" if action == ActionType.ON else "OFF"
            
            # 명령어 구성
            dbus_command = f"dbus-send --session --print-reply --dest=com.jibi.DeviceManager /com/jibi/DeviceManager com.jibi.DeviceManager.Method.RequestSetDevice string:'{installed_tool.device_id}' string:'{{\"state\":\"{state}\"}}'"
            
            if self.use_ssh and self.ssh_executor:
                # SSH를 통해 명령 실행
                if not self.ssh_executor.check_sshpass_installed():
                    print("sshpass가 설치되어 있지 않아 명령을 실행할 수 없습니다.")
                    return False
                
                if not self.ssh_executor.test_connection():
                    print("SSH 연결 테스트 실패. 원격 서버에 연결할 수 없습니다.")
                    return False
                
                success, output = self.ssh_executor.execute_command(dbus_command)
                if success:
                    print(f"실행 성공: {location.name}의 {tool.name} (ID: {installed_tool.device_id}) - {action.value}")
                    print(f"설명: {tool.actions[action]}")
                    return True
                else:
                    print(f"실행 실패: {output}")
                    return False
            else:
                # 로컬에서 명령 실행 (SSH를 사용하지 않는 경우)
                print(f"로컬에서 명령 실행: {dbus_command}")
                print(f"실행: {location.name}의 {tool.name} (ID: {installed_tool.device_id}) - {action.value}")
                print(f"설명: {tool.actions[action]}")
                return True
        else:
            # 기존 도구들의 실행 로직
            print(f"실행: {location.name}의 {tool.name} (ID: {installed_tool.device_id}) - {action.value}")
            print(f"설명: {tool.actions[action]}")
            return True

    def get_tool_locations_count(self, tool_name: str) -> int:
        """특정 도구가 설치된 위치의 개수를 반환합니다."""
        return sum(1 for tool in self.installed_tools if tool.tool_name == tool_name)

    def find_single_installed_tool(self, tool_name: str) -> Optional[Tuple[Tool, Location]]:
        """단일 설치된 도구와 위치 정보를 찾습니다."""
        installed = next((tool for tool in self.installed_tools if tool.tool_name == tool_name), None)
        if not installed:
            return None
            
        tool = self.tools.get(tool_name)
        location = self.locations.get(installed.location)
        if not tool or not location:
            return None
            
        return tool, location

# 사용 예시
# 이 파일은 모듈로 임포트하여 사용하세요.
# 실행은 run_controller.py를 사용하세요. 