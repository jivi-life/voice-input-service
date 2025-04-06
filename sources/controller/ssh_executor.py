import subprocess
import os

class SSHExecutor:
    """SSH를 통해 원격 서버에 명령을 실행하는 클래스"""
    
    def __init__(self, host="10.56.130.40", username="shoney", password="12tkdgjs"):
        self.host = host
        self.username = username
        self.password = password
        
    def check_sshpass_installed(self):
        """sshpass가 설치되어 있는지 확인하고, 없으면 설치 방법을 안내합니다."""
        try:
            result = subprocess.run(["which", "sshpass"], capture_output=True, text=True)
            if result.returncode != 0:
                print("sshpass가 설치되어 있지 않습니다. 다음 명령어로 설치하세요:")
                print("macOS: brew install sshpass")
                print("Ubuntu/Debian: sudo apt-get install sshpass")
                print("CentOS/RHEL: sudo yum install sshpass")
                return False
            return True
        except Exception as e:
            print(f"sshpass 확인 중 오류 발생: {str(e)}")
            return False
    
    def test_connection(self):
        """비밀번호를 사용하여 SSH 연결을 테스트합니다."""
        try:
            result = subprocess.run(
                ["sshpass", "-p", self.password, "ssh", "-o", "StrictHostKeyChecking=no", 
                 f"{self.username}@{self.host}", "echo", "SSH 연결 테스트 성공"],
                capture_output=True, text=True, timeout=5
            )
            if result.returncode == 0:
                print("SSH 연결 테스트 성공")
                return True
            else:
                print(f"SSH 연결 테스트 실패: {result.stderr}")
                return False
        except subprocess.TimeoutExpired:
            print("SSH 연결 시간 초과")
            return False
        except Exception as e:
            print(f"SSH 연결 테스트 중 오류 발생: {str(e)}")
            return False
    
    def execute_command(self, command):
        """원격 서버에서 명령을 실행합니다."""
        try:
            # SSH 명령어 구성 (비밀번호를 명령어에 직접 포함)
            ssh_command = f'sshpass -p "{self.password}" ssh -o StrictHostKeyChecking=no {self.username}@{self.host} "{command}"'
            
            print(f"실행 명령어: {ssh_command}")
            
            result = subprocess.run(ssh_command, shell=True, capture_output=True, text=True)
            if result.returncode == 0:
                print(f"실행 성공: {command}")
                print(f"출력: {result.stdout}")
                return True, result.stdout
            else:
                print(f"실행 실패: {result.stderr}")
                return False, result.stderr
        except Exception as e:
            print(f"실행 중 오류 발생: {str(e)}")
            return False, str(e) 