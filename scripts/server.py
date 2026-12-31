"""A small HTTP server for the acceptance test. Prints its port, then serves until it is stopped.

POST /echo returns the request body, with the content type of the request. Other paths are 404.
"""
from http.server import BaseHTTPRequestHandler, HTTPServer


class Handler(BaseHTTPRequestHandler):
    def do_POST(self):
        body = self.rfile.read(int(self.headers.get("content-length", 0)))
        found = self.path == "/echo"
        self.send_response(200 if found else 404)
        self.send_header("content-type", self.headers.get("content-type", "none"))
        self.send_header("content-length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def log_message(self, *_):
        pass


server = HTTPServer(("127.0.0.1", 0), Handler)
print(server.server_port, end="", flush=True)
server.serve_forever()
