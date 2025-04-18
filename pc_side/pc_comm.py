import serial
import serial.tools.list_ports
import sys
import time

# Packet framing constants
SYNC1 = 0xAA
SYNC2 = 0x55
PKT_TYPE_DATA = 0x01
PKT_TYPE_ACK  = 0x02
MAX_PAYLOAD_SIZE = 128

# Packet type names for display
PACKET_TYPE_NAMES = {
    PKT_TYPE_DATA: "DATA",
    PKT_TYPE_ACK: "ACK"
}

class CustomProtocol:
    def __init__(self, port=None, baud=115200, timeout=1):
        """
        Open the serial port at given baudrate.
        If port is None, will try to auto-detect the Pico.
        """
        if port is None:
            port = self._find_pico_port()
            if port is None:
                raise ValueError("No Pico found. Please specify port manually.")
        
        try:
            self.ser = serial.Serial(port, baud, timeout=timeout)
            # Give the connection time to stabilize
            time.sleep(2)
            print(f"Connected to {port} at {baud} baud")
        except serial.SerialException as e:
            print(f"Error opening {port}: {e}", file=sys.stderr)
            sys.exit(1)

    def _find_pico_port(self):
        """Try to find the Pico's port automatically."""
        ports = list(serial.tools.list_ports.comports())
        for port in ports:
            # Look for Pico in the port description
            if "Pico" in port.description or "RP2040" in port.description:
                return port.device
        return None

    def _checksum(self, data: bytes) -> int:
        """
        XOR all bytes in data to produce a 1‑byte checksum.
        """
        cs = 0
        for b in data:
            cs ^= b
        return cs

    def send(self, pkt_type: int, payload: bytes):
        """
        Build and send a packet: [SYNC1][SYNC2][TYPE][LEN][PAYLOAD...][CS]
        """
        if len(payload) > MAX_PAYLOAD_SIZE:
            raise ValueError(f"Payload too large: {len(payload)} > {MAX_PAYLOAD_SIZE}")
            
        length = len(payload)
        header = bytes([pkt_type, length])
        cs = self._checksum(header + payload)
        packet = bytes([SYNC1, SYNC2]) + header + payload + bytes([cs])
        
        # Debug print with packet type name
        type_name = PACKET_TYPE_NAMES.get(pkt_type, f"UNKNOWN(0x{pkt_type:02x})")
        print(f"Sending {type_name} packet: {[hex(b) for b in packet]}")
        
        self.ser.write(packet)
        self.ser.flush()  # Ensure all data is sent

    def receive(self):
        """
        Block until a full, checksum‑valid packet arrives.
        Returns (pkt_type, payload_bytes) or None on error.
        """
        # 1) Sync on sync bytes
        while True:
            # Read first sync byte
            b1 = self.ser.read(1)
            if not b1:
                print("Timeout waiting for sync byte 1")
                return None
            if b1[0] != SYNC1:
                continue
                
            # Read second sync byte
            b2 = self.ser.read(1)
            if not b2:
                print("Timeout waiting for sync byte 2")
                return None
            if b2[0] == SYNC2:
                print("Found sync bytes")
                break

        # 2) Read type and length
        hdr = self.ser.read(2)
        if len(hdr) < 2:
            print("Timeout reading header")
            return None
        pkt_type, length = hdr
        
        # Validate length
        if length > MAX_PAYLOAD_SIZE:
            print(f"Invalid packet length: {length} > {MAX_PAYLOAD_SIZE}")
            return None
            
        # Get packet type name
        type_name = PACKET_TYPE_NAMES.get(pkt_type, f"UNKNOWN(0x{pkt_type:02x})")
        print(f"Packet type: {type_name} (0x{pkt_type:02x}), Length: {length}")

        # 3) Read payload
        payload = self.ser.read(length)
        if len(payload) != length:
            print(f"Timeout reading payload. Expected {length} bytes, got {len(payload)}")
            return None

        # 4) Read checksum
        cs_recv = self.ser.read(1)
        if len(cs_recv) != 1:
            print("Timeout reading checksum")
            return None

        # 5) Validate checksum
        cs_calc = self._checksum(hdr + payload)
        if cs_calc != cs_recv[0]:
            print(f"Checksum mismatch: calculated={hex(cs_calc)}, received={hex(cs_recv[0])}")
            raise ValueError("Checksum mismatch")

        print(f"Received valid {type_name} packet: type=0x{pkt_type:02x}, length={length}")
        return pkt_type, payload

    def close(self):
        """Close the serial port."""
        if hasattr(self, 'ser') and self.ser.is_open:
            self.ser.close()
            print("Serial port closed")


def list_available_ports():
    """List all available serial ports."""
    ports = list(serial.tools.list_ports.comports())
    if not ports:
        print("No serial ports found")
        return
    
    print("\nAvailable ports:")
    for port in ports:
        print(f"  {port.device}: {port.description}")


def main():
    # List available ports first
    list_available_ports()
    
    # Try to auto-detect Pico port
    try:
        proto = CustomProtocol()
    except ValueError as e:
        print(f"\nError: {e}")
        print("Please specify the correct port manually.")
        sys.exit(1)

    print("\nWaiting for data from Pico...")
    
    try:
        while True:
            # Wait for the Pico to send us a DATA packet
            pkt = proto.receive()
            if pkt is None:
                print("No packet received (timeout or error).")
                continue
                
            pkt_type, payload = pkt
            if pkt_type == PKT_TYPE_DATA:
                # Decode and display the pico's message
                try:
                    text = payload.decode('utf-8')
                except UnicodeDecodeError:
                    text = payload.hex()
                print(f"Pico → PC [DATA]: {text}")

                # Send back an empty ACK packet
                proto.send(PKT_TYPE_ACK, b"")
                print("PC → Pico [ACK] sent.")
            else:
                print(f"Unexpected packet type: {PACKET_TYPE_NAMES.get(pkt_type, f'UNKNOWN(0x{pkt_type:02x})')}")
                
    except KeyboardInterrupt:
        print("\nExiting...")
    finally:
        proto.close()


if __name__ == "__main__":
    main()
    