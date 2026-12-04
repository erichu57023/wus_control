# This class provides a remote server controller to interface with a wireless ultrasound (WUS) device through Bluetooth 
# Low Energy (BLE) for experiment design.

import asyncio
import struct
from constants import *
from bleak import BleakScanner, BleakClient
from bleak.exc import BleakCharacteristicNotFoundError


class WUS_Server:
    def __init__(self, address=None):
        self.address = address
        self.device = None
        self.client = None

    async def __aenter__(self):
        await self.connect()
        return self
    
    async def __aexit__(self, exc_type, exc_value, exc_tb):
        await self.disconnect()
        if exc_type is not None:
            print(f"An exception occurred within 'with' block: {exc_value}")
        return False

    async def __read(self, command_uuid):
        result = await self.client.read_gatt_char(command_uuid)
        await asyncio.sleep(0.05)
        return result

    async def __write(self, command_uuid, value_bytes):
        try:
            # print([char.uuid[4:8] for _, char in self.client.services.characteristics.items()])
            await self.client.write_gatt_char(command_uuid, value_bytes, response=True)
            await asyncio.sleep(0.05)
        except BleakCharacteristicNotFoundError:
            pass

        # command_char = self.client.services.get_characteristic(command_uuid)
        #         value_view = memoryview(value_bytes)
        # offset = 0
        # total_bytes = len(value_view)
        # chunk_size = command_char.max_write_without_response_size
        # while offset < total_bytes: 
        #     await self.client.write_gatt_char(command_char, value_view[offset : offset + chunk_size], response=False)
        #     offset += chunk_size
        #     await asyncio.sleep(0.05)

    async def connect(self, timeout=5, **kwargs):
        # if self.client is not None:
        #     await self.client.disconnect()
        #     self.client = None
        #     await asyncio.sleep(2)

        scanner = BleakScanner()
        if self.address is None:
            discovered_device = await scanner.find_device_by_name(name=DEVICE_NAME, timeout=timeout)
        else:
            discovered_device = await scanner.find_device_by_address(self.address, timeout=timeout)

        if discovered_device is None:
            raise Exception(f"WUS_Server.connect: WUS device not found within {timeout} s.")
        else:
            print(f"Discovered WUS device #{discovered_device.address}")
            self.device = discovered_device
            self.address = discovered_device.address

        self.client = BleakClient(self.device, services=[CONST_SETTING_SRV_UUID, MUT_SETTING_SRV_UUID], pair=False, winrt={"use_cached_services": False}, **kwargs)
        await self.client.connect()
        await asyncio.sleep(1)
        print(f"Connected to WUS #{self.address}")

    async def disconnect(self):
        if self.client is not None and self.client.is_connected:
            await self.stop()
            await self.client.disconnect()
            print("Disconnected from WUS device.")

    async def start(self):
        await self.__write(ENABLE_UUID, b"\x01")

    async def stop(self):
        await self.__write(ENABLE_UUID, b"\x00")

    # Read-only settings
    async def is_connected(self):
        return self.client.is_connected if self.client is not None else False
    
    async def is_enabled(self):
        return bool(int.from_bytes(await self.__read(ENABLE_UUID), byteorder="little"))
    
    async def get_cs_tuss4470(self):
        return int.from_bytes(await self.__read(TUSS4470_UUID), byteorder="little")

    async def get_cs_ad9833(self):
        return int.from_bytes(await self.__read(AD9833_UUID), byteorder="little")
    
    async def get_cs_burst_ctrl(self):
        return int.from_bytes(await self.__read(BURST_CTRL_UUID), byteorder="little")
    
    async def get_regulated_mode(self):
        return bool(int.from_bytes(await self.__read(REGULATED_MODE_UUID), byteorder="little"))
    
    async def get_pre_driver_mode(self):
        return bool(int.from_bytes(await self.__read(PRE_DRIVER_MODE_UUID), byteorder="little"))
    
    async def get_hi_current_mode(self):
        return bool(int.from_bytes(await self.__read(CURRENT_MODE_UUID), byteorder="little"))

    async def get_io_mode(self):
        return int.from_bytes(await self.__read(IO_MODE_UUID), byteorder="little")

    # Read-write settings
    async def get_voltage_v(self):
        return int.from_bytes(await self.__read(VOLTAGE_UUID), byteorder="little")
    
    async def set_voltage_v(self, value : int):
        assert 5 <= value <= 20, "Voltage (V) must be between 5 and 20."
        await self.__write(VOLTAGE_UUID, int(value).to_bytes(1, byteorder="little", signed=False))
        print(f"Voltage set to {value} V")

    async def get_pulse_count(self):
        return int.from_bytes(await self.__read(PULSE_CT_UUID), byteorder="little")

    async def set_pulse_count(self, value : int):
        assert 0 <= value <= 63, "Pulse count must be between 0 and 63."
        await self.__write(PULSE_CT_UUID, int(value).to_bytes(1, byteorder="little", signed=False))
        print(f"Pulse Count set to {value if value > 0 else "continuous"}")

    async def get_frequency_hz(self):
        return struct.unpack("<f", await self.__read(FREQUENCY_UUID))[0]

    async def set_frequency_hz(self, value : float):
        assert value > 0, "Frequency (Hz) must be positive."
        await self.__write(FREQUENCY_UUID, struct.pack("<f", value))
        print(f"Fundamental frequency set to {value / 1e6} MHz")
    
    async def get_timeout_ms(self):
        return int.from_bytes(await self.__read(TIMEOUT_UUID), byteorder="little")

    async def set_timeout_ms(self, value : int):
        assert 0 <= value <= 0xFFFFFFFF, "Timeout (ms) must fit in a uint32."
        await self.__write(TIMEOUT_UUID, int(value).to_bytes(4, byteorder="little", signed=False))
        print(f"Timeout set to {value / 1e3} s")
    
    async def get_burst_period_us(self):
        return int.from_bytes(await self.__read(BURST_PD_UUID), byteorder="little")

    async def set_burst_period_us(self, value : int):
        assert 0 <= value <= 0xFFFFFFFF, "Burst pulse duration (us) must fit in a uint32."
        await self.__write(BURST_PD_UUID, int(value).to_bytes(4, byteorder="little", signed=False))
        print(f"Burst Period set to {value / 1e3} ms")

    async def get_stim_period_us(self):
        return int.from_bytes(await self.__read(STIM_PD_UUID), byteorder="little")

    async def set_stim_period_us(self, value : int):
        assert 0 <= value <= 0xFFFFFFFF, "Stim pulse duration (us) must fit in a uint32."
        await self.__write(STIM_PD_UUID, int(value).to_bytes(4, byteorder="little", signed=False))
        print(f"Stim Period set to {value / 1e6} s")

    async def get_burst_dc(self):
        return struct.unpack("<f", await self.__read(BURST_DC_UUID))[0]
    
    async def set_burst_dc(self, value : float):
        assert 0.0 < value <= 100.0, "Burst duty cycle (%) must be between 0 and 100."
        await self.__write(BURST_DC_UUID, struct.pack("<f", value))
        print(f"Burst DC set to {value}%")

    async def get_stim_dc(self):
        return struct.unpack("<f", await self.__read(STIM_DC_UUID))[0]

    async def set_stim_dc(self, value : float):
        assert 0.0 < value <= 100.0, "Stim duty cycle (%) must be between 0 and 100."
        await self.__write(STIM_DC_UUID, struct.pack("<f", value))
        print(f"Stim DC set to {value}%")

    
    async def get_dc_sequence(self):
        seq = list(await self.client.read_gatt_char(DCSEQ_UUID))
        seq = [round(x * 100 / 255, 2) for x in seq]  # Scale back from 0-255 to 0-100%
        return seq

    async def set_dc_sequence(self, value : list):
        assert isinstance(value, list) and \
            all(isinstance(x, (float, int)) and 0.0 <= x <= 100.0 for x in value), \
            "DC sequence must be a list of floats between 0 and 100."
        value_uint8 = [round(x * 255 / 100) for x in value]  # Scale duty cycle from 0-100% to 0-255
        if value_uint8[-1] != 0:  # Ensure the sequence ends with a 0% duty cycle to prevent continuous stimulation
            value_uint8.append(0)
        await self.__write(DCSEQ_UUID, bytes(value_uint8))
        print(f"DC Sequence set to [{', '.join(map(str, value))}]%")

    async def disable_dc_sequence(self):
        await self.__write(DCSEQ_UUID, b"\x00")


    async def get_mutable_settings(self):
        return {
            "is_enabled": await self.is_enabled(),
            "voltage_v": await self.get_voltage_v(),
            "pulse_count": await self.get_pulse_count(),
            "frequency_hz": await self.get_frequency_hz(),
            "timeout_ms": await self.get_timeout_ms(),
            "burst_period_us": await self.get_burst_period_us(),
            "stim_period_us": await self.get_stim_period_us(),
            "burst_dc": await self.get_burst_dc(),
            "stim_dc": await self.get_stim_dc(),
            "dc_sequence": await self.get_dc_sequence()
        }

    async def get_all_settings(self):
        settings = await self.get_mutable_settings()
        settings |= {
            "cs_tuss4470": await self.get_cs_tuss4470(),
            "cs_ad9833": await self.get_cs_ad9833(),
            "cs_burst_ctrl": await self.get_cs_burst_ctrl(),
            "regulated_mode": await self.get_regulated_mode(),
            "pre_driver_mode": await self.get_pre_driver_mode(),
            "hi_current_mode": await self.get_hi_current_mode(),
            "io_mode": await self.get_io_mode()
        }
        return settings
