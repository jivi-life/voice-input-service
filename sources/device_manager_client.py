import dbus
from utils import logger

class DeviceManagerClient:
    def __init__(self):
        self.device_id_name_dict = {}

        # com.jibi.DeviceManager service 연결
        self.session_bus = dbus.SessionBus()
        self.proxy = self.session_bus.get_object('com.jibi.DeviceManager', '/com/jibi/DeviceManager')

        # proxy methods
        self.get_device_id_name_list = self.proxy.get_dbus_method('GetDeviceIdNameList', 'com.jibi.DeviceManager.Method')
        self.get_device_info = self.proxy.get_dbus_method('GetDeviceInfo', 'com.jibi.DeviceManager.Method')
        self.request_set_device_name = self.proxy.get_dbus_method('RequestSetDeviceName', 'com.jibi.DeviceManager.Method')
        self.request_set_device_status = self.proxy.get_dbus_method('RequestSetDevice', 'com.jibi.DeviceManager.Method')
        self.request_remove_device = self.proxy.get_dbus_method('RequestDeviceRemove', 'com.jibi.DeviceManager.Method')
        self.request_zigbee_permit_join = self.proxy.get_dbus_method('RequestZigbeePermitJoin', 'com.jibi.DeviceManager.Method')

    def get_device_id_name_list(self):
        """
        Get Device ID and Name list

        dbus-send --session --print-reply --dest=com.jibi.DeviceManager \
        /com/jibi/DeviceManager com.jibi.DeviceManager.Method.GetDeviceIdNameList
        """
        try:
            result = self.get_device_id_name_list()
            # key: 0x70b3d52b6005b65d, value: 내 콘센트
            logger.info(f"Device ID Name List: {result}")
            self.device_id_name_dict = result

            return result
        except dbus.DBusException as e:
            print(f"DBus Error: {e}")
            logger.error(f"DBus Error: {e}")
            return None
    
    def get_device_info(self, device_id):
        """
        Get Device info
        :param device_id: Device ID(string)

        dbus-send --session --print-reply --dest=com.jibi.DeviceManager \
        /com/jibi/DeviceManager com.jibi.DeviceManager.Method.GetDeviceInfo \
        string:"0x70b3d52b6005b65d"
        """
        try:
            result = self.get_device_info(device_id)
            logger.info(f"Device [{device_id}] Info: {result}")
            return result
        except dbus.DBusException as e:
            logger.error(f"DBus Error: {e}")
            return None

    def request_set_device_name(self, device_id, device_name):
        """
        Set Device Name
        :param device_id: Device ID(string)
        :param name: Device Name(string)

        dbus-send --session --print-reply --dest=com.jibi.DeviceManager \
        /com/jibi/DeviceManager \
        com.jibi.DeviceManager.Method.RequestSetDeviceName \
        string:"0x70b3d52b6005b65d" string:"나의 콘센트"
        """
        try:
            result = self.request_set_device_name(device_id, device_name)
            logger.info(f"Device [{device_id}] Info: {result}")
            return result
        except dbus.DBusException as e:
            logger.error(f"DBus Error: {e}")
            return None

    def request_set_device_status(self, device_id, status):
        """
        Set Device Status
        :param device_id: Device ID(string)
        :param status: Status (e.g., '{"state":"ON"}')

        dbus-send --session --print-reply --dest=com.jibi.DeviceManager \
        /com/jibi/DeviceManager com.jibi.DeviceManager.Method.RequestSetDevice \
        string:"0x70b3d52b6005b65d" string:'{"state":"ON"}'

        dbus-send --session --print-reply --dest=com.jibi.DeviceManager \
        /com/jibi/DeviceManager com.jibi.DeviceManager.Method.RequestSetDevice \
        string:"나의 콘센트" string:'{"state":"ON"}'
        """
        try:
            result = self.request_set_device_status(device_id, status)
            return result
        except dbus.DBusException as e:
            logger.error(f"DBus Error: {e}")
            return None

    def request_remove_device(self, device_id, bf1=False, bf2=False):
        """
        Request Remove Device
        :param device_id: Device ID(string)

        dbus-send --session --print-reply --dest=com.jibi.DeviceManager \
        /com/jibi/DeviceManager com.jibi.DeviceManager.Method.RequestDeviceRemove \
        string:"0x70b3d52b6005b65d" boolean:false boolean:false

        dbus-send --session --print-reply --dest=com.jibi.DeviceManager \
        /com/jibi/DeviceManager com.jibi.DeviceManager.Method.RequestDeviceRemove \
        string:"나의 콘센트" boolean:false boolean:false
        """
        try:
            result = self.request_remove_device(device_id, bf1, bf2)
            return result
        except dbus.DBusException as e:
            logger.error(f"DBus Error: {e}")
            return None

    def request_zigbee_permit_join(self, duration=30):
        """
        Pairing 
        :param device_id: Device ID(string)
        :param duration: sec(int)

        dbus-send --session --print-reply --dest=com.jibi.DeviceManager \
        /com/jibi/DeviceManager com.jibi.DeviceManager.Method.RequestZigbeePermitJoin \
        int32:30
        """
        try:
            result = self.request_zigbee_permit_join(duration)
            return result
        except dbus.DBusException as e:
            logger.error(f"DBus Error: {e}")
            return None        