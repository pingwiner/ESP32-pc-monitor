
import re
import subprocess
import threading
import logging

logger = logging.getLogger(__name__)

class PowerMetricsCollector:
    def __init__(self):
        self.data = {
            "p_frequency_mhz": 0,
            "e_frequency_mhz": 0,
            "cpu_power_mw": 0,
            "gpu_power_mw": 0,
            "thermal_pressure": "Unknown"
        }

        self.lock = threading.Lock()
        self.process = None

    def start(self):
        try:
            self.process = subprocess.Popen(
                [
                    "sudo", "-n",
                    "/usr/bin/powermetrics",
                    "--samplers", "cpu_power,thermal",
                    "-i", "1000"
                ],
                stdout=subprocess.PIPE,
                stderr=subprocess.STDOUT,
                text=True,
                bufsize=1
            )

            threading.Thread(
                target=self._read_output,
                daemon=True
            ).start()

            logger.info("powermetrics collector started")

        except Exception:
            logger.exception("Cannot start powermetrics")

    def _read_output(self):
        patterns = {
            "p_frequency_mhz": r"P-Cluster HW active frequency:\s*(\d+)",
            "e_frequency_mhz": r"E-Cluster HW active frequency:\s*(\d+)",
            "cpu_power_mw": r"CPU Power:\s*(\d+)",
            "gpu_power_mw": r"GPU Power:\s*(\d+)",
            "thermal_pressure": r"Current pressure level:\s*(\w+)"
        }

        for line in self.process.stdout:
            with self.lock:
                for key, pattern in patterns.items():
                    match = re.search(pattern, line)
                    if match:
                        value = match.group(1)

                        if key == "thermal_pressure":
                            self.data[key] = value
                        else:
                            self.data[key] = int(value)

    def get_data(self):
        with self.lock:
            return self.data.copy()


power_metrics = PowerMetricsCollector()
