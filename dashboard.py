from http.server import HTTPServer, BaseHTTPRequestHandler
from urllib.parse import urlparse, parse_qs
import subprocess
import json
import os

BASE = os.path.dirname(os.path.abspath(__file__))

class Dashboard(BaseHTTPRequestHandler):

    def send_data(self, data, content_type="application/json"):
        self.send_response(200)
        self.send_header("Content-Type", content_type)
        self.send_header("Access-Control-Allow-Origin", "*")
        self.end_headers()
        self.wfile.write(data.encode())

    def do_GET(self):
        parsed = urlparse(self.path)

        if parsed.path == "/":
            try:
                with open(os.path.join(BASE, "index.html")) as f:
                    self.send_data(f.read(), "text/html")
            except FileNotFoundError:
                self.send_error(404, "index.html not found")
            return

        if parsed.path == "/api/disk":
            result = subprocess.run(
                [os.path.join(BASE, "disk_analyzer")],
                capture_output=True, text=True
            )
            self.send_data(json.dumps({"output": result.stdout}))
            return

        if parsed.path == "/api/folder":
            params = parse_qs(parsed.query)
            folder = params.get("path", [os.path.expanduser("~")])[0]

            result = subprocess.run(
                [os.path.join(BASE, "folder_analyzer")],
                input=folder + "\n",
                capture_output=True, text=True
            )
            self.send_data(json.dumps({"output": result.stdout}))
            return
        if parsed.path == "/api/logs":

            log_files = [
                "activity_log.txt",
                "open_activity_log.txt"
            ]

            all_lines = []

            for filename in log_files:

                log_path = os.path.join(BASE, filename)

                if os.path.exists(log_path):

                    with open(log_path, "r") as f:
                        all_lines.extend(f.readlines())

            all_lines.sort()

            output = "".join(all_lines[-100:])

            if not output:
                output = "No activity recorded yet."

            self.send_data(json.dumps({"output": output}))
            return

server = HTTPServer(("127.0.0.1", 8000), Dashboard)

print("Dashboard running at http://127.0.0.1:8000")
server.serve_forever()
