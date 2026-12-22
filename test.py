import os
import select
import subprocess
import termios
import time
import unittest


class Loopback(unittest.TestCase):
    def check_port(self, expected):
        master, slave = os.openpty()
        self.addCleanup(os.close, master)
        self.addCleanup(os.close, slave)
        original = termios.tcgetattr(slave)
        with subprocess.Popen(["./uart", os.ttyname(slave)]) as proc:
            data = b""
            while len(data) < 6:
                self.assertTrue(select.select([master], [], [], 2)[0])
                data += os.read(master, 6 - len(data))
            self.assertEqual(data, bytes.fromhex("00 55 aa ff 0d 0a"))
            os.write(master, data[:2])
            time.sleep(0.02)
            if expected != 2:
                os.write(master, data[2:] if expected == 0 else bytes(4))
            self.assertEqual(proc.wait(timeout=3), expected)
        self.assertEqual(termios.tcgetattr(slave), original)

    def test_split_echo(self):
        self.check_port(0)

    def test_partial_timeout(self):
        self.check_port(2)

    def test_corruption(self):
        self.check_port(3)


if __name__ == "__main__":
    unittest.main(verbosity=2)
