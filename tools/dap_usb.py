"""Exclusive local CMSIS-DAP bulk connection for the ARGUS bench client."""
import struct
import time


class DapUsb:
    def __init__(self, vid=0xcafe, pid=0x4010):
        import usb.core
        import usb.util

        matches = list(usb.core.find(find_all=True, idVendor=vid, idProduct=pid))
        if len(matches) != 1:
            raise OSError(f"Expected one {vid:04x}:{pid:04x} probe, found {len(matches)}")
        self.dev = matches[0]
        self.util = usb.util
        config = self.dev.get_active_configuration()
        candidates = [
            interface for interface in config if interface.bInterfaceClass == 0xff
            and "CMSIS-DAP" in (self.util.get_string(self.dev, interface.iInterface) or "")
        ]
        if len(candidates) != 1:
            raise OSError("Expected one named CMSIS-DAP bulk interface")
        interface = candidates[0]
        for endpoint in interface:
            if self.util.endpoint_type(endpoint.bmAttributes) != self.util.ENDPOINT_TYPE_BULK:
                continue
            if endpoint.bEndpointAddress & 0x80:
                self.endpoint_in = endpoint.bEndpointAddress
            else:
                self.endpoint_out = endpoint.bEndpointAddress
        if not hasattr(self, "endpoint_in") or not hasattr(self, "endpoint_out"):
            raise OSError("CMSIS-DAP interface does not expose both bulk endpoints")
        self.util.claim_interface(self.dev, interface.bInterfaceNumber)

    def close(self):
        self.util.dispose_resources(self.dev)

    def call(self, packet, timeout=1500):
        written = self.dev.write(self.endpoint_out, bytes(packet), timeout=timeout)
        if written != len(packet):
            raise OSError("Short USB command write")
        reply = bytes(self.dev.read(self.endpoint_in, 64, timeout=timeout))
        if not reply or reply[0] != packet[0]:
            raise OSError(f"Mismatched reply for command 0x{packet[0]:02x}")
        return reply

    def expect(self, packet, status=0, timeout=1500):
        reply = self.call(packet, timeout)
        if len(reply) < 2 or reply[1] != status:
            raise OSError(f"Command 0x{packet[0]:02x} failed: {reply.hex()}")

    def dp(self, operation, value=0):
        packet = bytes((5, 0, 1, operation))
        if not operation & 2:
            packet += struct.pack("<I", value)
        reply = self.call(packet)
        if len(reply) < 3 or reply[1:3] != b"\x01\x01":
            raise OSError(f"DP register 0x{operation:x} failed: {reply.hex()}")
        if operation & 2:
            if len(reply) != 7:
                raise OSError(f"Truncated DP register value: {reply.hex()}")
            return struct.unpack_from("<I", reply, 3)[0]
        return None

    def connect(self, hz):
        self.expect((2, 1), 1)
        self.expect(b"\x11" + struct.pack("<I", hz))
        self.expect((4, 0, 64, 0, 0, 0))
        # SWJ line reset, JTAG-to-SWD selection LSB first, line reset, then idle.
        sequence = b"\xff" * 7 + b"\x9e\xe7" + b"\xff" * 7 + b"\x00"
        self.expect(bytes((0x12, len(sequence) * 8)) + sequence)
        identity = self.dp(2)
        if identity in (0, 0xffffffff):
            raise OSError(f"Unusable SWD debug-port identity 0x{identity:08x}")
        self.dp(0, 0x1e)
        self.dp(8, 0)
        self.dp(4, 0x50000000)
        deadline = time.monotonic() + 0.5
        while self.dp(6) & 0xa0000000 != 0xa0000000:
            if time.monotonic() >= deadline:
                raise OSError("SWD debug/system power acknowledgement did not arrive")
            time.sleep(0.01)
        return identity
