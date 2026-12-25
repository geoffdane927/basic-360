#!/usr/bin/env python3
"""Upload BASIC-360 to an Xbox 360 running XBDM, then launch it.

Default target is Neighborhood name "Jtag". Override with --host or edit
XBOX360_HOST in Basic360.vcproj. XBDM must be active on TCP port 730.
"""
import argparse
import os
import socket
import sys
import time

PORT = 730


class XBDM:
    def __init__(self, host, timeout=15):
        self.sock = socket.create_connection((host, PORT), timeout=timeout)
        self.sock.settimeout(timeout)
        self.file = self.sock.makefile("rwb")
        greeting = self.line()
        if not greeting.startswith("201"):
            raise RuntimeError("Unexpected XBDM greeting: " + greeting)

    def line(self):
        data = self.file.readline()
        if not data:
            raise RuntimeError("Xbox closed the XBDM connection")
        return data.decode("latin-1").rstrip("\r\n")

    def command(self, command):
        self.file.write((command + "\r\n").encode("latin-1"))
        self.file.flush()
        response = self.line()
        if response.startswith("202"):
            lines = []
            while True:
                line = self.line()
                if line == ".":
                    break
                lines.append(line)
            return "202", "\n".join(lines)
        return response[:3], response[5:] if len(response) > 5 else response

    def send_file(self, local_path, remote_path):
        size = os.path.getsize(local_path)
        self.file.write(('sendfile name="%s" length=%d\r\n' %
                         (remote_path, size)).encode("latin-1"))
        self.file.flush()
        response = self.line()
        if not response.startswith("204"):
            raise RuntimeError("XBDM sendfile refused: " + response)
        with open(local_path, "rb") as source:
            while True:
                block = source.read(1024 * 1024)
                if not block:
                    break
                self.file.write(block)
        self.file.flush()
        result = self.line()
        if not result.startswith("200"):
            raise RuntimeError("Upload failed: " + result)
        return result

    def close(self):
        try:
            self.file.write(b"bye\r\n")
            self.file.flush()
        except OSError:
            pass
        try:
            self.sock.close()
        except OSError:
            pass


def deploy(host, local, remote):
    directory = remote.rsplit("\\", 1)[0]
    client = XBDM(host, timeout=240)
    try:
        code, message = client.command('mkdir name="%s"' % directory)
        print("Directory check: %s %s" % (code, message))
        try:
            result = client.send_file(local, remote)
            print("Uploaded: " + result)
        except RuntimeError as exc:
            if "413" not in str(exc):
                raise
            print("Previous build is still running; cold-rebooting console...")
            client.command("magicboot cold")
            client.close()
            client = None
            for attempt in range(40):
                time.sleep(3)
                try:
                    client = XBDM(host, timeout=8)
                    break
                except OSError:
                    continue
            if client is None:
                raise RuntimeError("Console did not return after reboot")
            time.sleep(5)
            result = client.send_file(local, remote)
            print("Uploaded after reboot: " + result)
    finally:
        if client is not None:
            client.close()

    client = XBDM(host, timeout=30)
    try:
        code, message = client.command('magicboot title="%s" directory="%s"' %
                                       (remote, directory))
        if code != "200":
            raise RuntimeError("Launch failed: %s %s" % (code, message))
        print("Launched %s on %s" % (remote, host))
    finally:
        client.close()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--host", default="Jtag",
                        help="Xbox Neighborhood name or console IP")
    parser.add_argument("--xex", required=True, help="built default.xex")
    parser.add_argument("--remote", default=r"Hdd1:\Basic360\default.xex")
    args = parser.parse_args()
    if not os.path.isfile(args.xex):
        parser.error("XEX does not exist: " + args.xex)
    try:
        deploy(args.host, args.xex, args.remote)
    except (OSError, RuntimeError) as exc:
        print("BASIC-360 deployment failed: %s" % exc, file=sys.stderr)
        print("Check the Neighborhood name/IP, XBDM plugin and TCP port 730.",
              file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
