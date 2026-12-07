"""Serves an exported web build on this computer only, and saves what the determinism test sends back.

    python tools/serve_web.py <export folder> <port> <result file>
"""
import functools
import http.server
import pathlib
import sys


class Handler(http.server.SimpleHTTPRequestHandler):
    result = pathlib.Path()

    def do_POST(self):
        length = int(self.headers.get("Content-Length", "0"))
        if self.path.split("?")[0].rsplit("/", 1)[-1] != "result" or not 0 < length < 4_000_000:
            self.send_error(404)
            return
        self.result.write_bytes(self.rfile.read(length))
        self.send_response(204)
        self.end_headers()

    def end_headers(self):
        self.send_header("Cache-Control", "no-store")
        super().end_headers()

    def log_message(self, *args):
        pass


def main() -> int:
    folder, port, result = sys.argv[1], int(sys.argv[2]), pathlib.Path(sys.argv[3])
    Handler.result = result
    Handler.extensions_map = {**http.server.SimpleHTTPRequestHandler.extensions_map, ".wasm": "application/wasm", ".js": "text/javascript"}
    server = http.server.ThreadingHTTPServer(("127.0.0.1", port), functools.partial(Handler, directory=folder))
    server.serve_forever()
    return 0


if __name__ == "__main__":
    sys.exit(main())
