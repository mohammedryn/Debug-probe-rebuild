"""Exclusive local CMSIS-DAP bulk connection for the ARGUS bench client."""
import struct
import time


class DapUsb:
    def __init__(self):
        import usb.core
        import usb.util

        matches = list(usb.core.find(find_all=True, idVendor=0xcafe, idProduct=0x4010))
        if len(matches) != 1:
            raise OSError(f"Expected one ARGUS probe, found {len(matches)}")
        self.dev = matches[0]
        self.util = usb.util
        config = self.dev.get_active_configuration()
        interface = config[(0, 0)]
        if usb.util.get_string(self.dev, interface.iInterface) != "ARGUS CMSIS-DAP":
            raise OSError("The device does not identify its bulk interface as ARGUS CMSIS-DAP")
        self.util.claim_interface(self.dev, 0)

    def close(self):
        self.util.dispose_resources(self.dev)

    def call(self, packet):
        written = self.dev.write(0x01, bytes(packet), timeout=1500)
        if written != len(packet):
            raise OSError("Short USB command write")
        reply = bytes(self.dev.read(0x81, 64, timeout=1500))
        if not reply or reply[0] != packet[0]:
            raise OSError(f"Mismatched reply for command 0x{packet[0]:02x}")
        return reply

    def expect(self, packet, status=0):
        reply = self.call(packet)
        if len(reply) < 2 or reply[1] != status:
            raise OSError(f"Command 0x{packet[0]:02x} failed: {reply.hex()}")
