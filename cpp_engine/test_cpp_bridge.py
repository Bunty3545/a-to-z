"""
Test Verification Script for Native C++ Background Engine
Tests UDP loopback communication (Port 54322) with cpp_background_engine.exe.
"""

import socket
import time
import subprocess
import os

CPP_EXE = os.path.join(os.path.dirname(__file__), "cpp_background_engine.exe")

def send_command(cmd, timeout=3.0):
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.settimeout(timeout)
    try:
        sock.sendto(cmd.encode("utf-8"), ("127.0.0.1", 54322))
        data, _ = sock.recvfrom(2048)
        return data.decode("utf-8")
    finally:
        sock.close()

def main():
    print(f"[*] Starting C++ Background Engine: {CPP_EXE}")
    proc = subprocess.Popen([CPP_EXE])
    time.sleep(1.0)

    try:
        print("[*] Testing 'PING' command...")
        res = send_command("PING")
        print(f"    <- Response: {res}")
        assert "PONG" in res, "Failed PING test"

        print("[*] Testing 'STATUS' command...")
        res = send_command("STATUS")
        print(f"    <- Response: {res}")
        assert "STATUS:OK" in res, "Failed STATUS test"

        print("[*] Testing 'CAPTURE' command (GDI Hardware Screen Capture)...")
        res = send_command("CAPTURE")
        print(f"    <- Response: {res}")
        assert "OK:CAPTURED" in res, "Failed CAPTURE test"

        # Verify bitmap was created
        bmp_path = os.path.join(os.path.dirname(__file__), "latest_capture.bmp")
        if os.path.exists(bmp_path):
            print(f"    [+] Verified BMP output file created: {bmp_path} (Size: {os.path.getsize(bmp_path):,} bytes)")
        else:
            print("    [!] BMP file not found")

        print("\n[SUCCESS] C++ Background Engine passed all verification tests!")

    finally:
        print("[*] Sending 'EXIT' command to gracefully stop C++ background engine...")
        try:
            res = send_command("EXIT", timeout=1.0)
            print(f"    <- Response: {res}")
        except Exception:
            pass
        time.sleep(0.5)
        proc.poll()
        if proc.returncode is None:
            proc.terminate()
        print("[*] Test completed and engine cleanly stopped.")

if __name__ == "__main__":
    main()
