"""Lets the Asset Library app send the current outfit to Blender ("Send to Blender").

A small HTTP server on 127.0.0.1 (this computer only):

    GET  /ping     {"app": "blender", "blender": "5.3.0", "addon": "1.0.0"}
    POST /import   {"character_id": "<uuid>" | null, "item_ids": ["<uuid>", ...]}  -> 202

The app only sends model ids; Blender downloads the files from the backend itself, so nothing
but Asset Library models can be imported this way. Requests from web pages are refused (they
carry an Origin header), so a website can't drive it.

The server runs on a background thread; imports happen on Blender's main thread through
bpy.app.timers, because bpy must not be used from other threads.
"""

from __future__ import annotations

import json
import queue
import threading
import uuid
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

MAX_BODY = 64 * 1024
MAX_ITEMS = 100

requests: "queue.Queue[dict]" = queue.Queue()
_server: ThreadingHTTPServer | None = None
_thread: threading.Thread | None = None
_info: dict = {}


def _uuid(value) -> str | None:
    try:
        return str(uuid.UUID(str(value)))
    except (ValueError, TypeError, AttributeError):
        return None


class _Handler(BaseHTTPRequestHandler):
    server_version = "AssetLibraryBlender/1"

    def log_message(self, *args):     # keep Blender's console quiet
        pass

    def _send(self, status: int, body: dict) -> None:
        data = json.dumps(body).encode()
        self.send_response(status)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(data)))
        self.end_headers()
        self.wfile.write(data)

    def _from_browser(self) -> bool:
        return self.headers.get("Origin") is not None

    def do_GET(self):
        if self._from_browser():
            return self._send(403, {"detail": "Not allowed from a web page"})
        if self.path.split("?")[0] == "/ping":
            return self._send(200, {"app": "blender", **_info})
        self._send(404, {"detail": "Not found"})

    def do_POST(self):
        if self._from_browser():
            return self._send(403, {"detail": "Not allowed from a web page"})
        if self.path.split("?")[0] != "/import":
            return self._send(404, {"detail": "Not found"})
        if not self.headers.get("Content-Type", "").startswith("application/json"):
            return self._send(415, {"detail": "Send JSON"})
        length = int(self.headers.get("Content-Length") or 0)
        if length <= 0 or length > MAX_BODY:
            return self._send(413, {"detail": "Body missing or too large"})
        try:
            body = json.loads(self.rfile.read(length))
        except ValueError:
            return self._send(400, {"detail": "Not valid JSON"})
        if not isinstance(body, dict):
            return self._send(400, {"detail": "Expected an object"})

        character = body.get("character_id")
        character_id = _uuid(character) if character else None
        raw_items = body.get("item_ids") or []
        if (character and character_id is None) or not isinstance(raw_items, list) or len(raw_items) > MAX_ITEMS:
            return self._send(422, {"detail": "character_id / item_ids must be model ids"})
        item_ids = [_uuid(i) for i in raw_items]
        if None in item_ids:
            return self._send(422, {"detail": "item_ids must be model ids"})
        if character_id is None and not item_ids:
            return self._send(422, {"detail": "Nothing to import"})

        requests.put({"character_id": character_id, "item_ids": list(dict.fromkeys(item_ids))})
        self._send(202, {"queued": True})


def start(port: int, info: dict) -> str | None:
    """Starts listening; returns an error message, or None."""
    global _server, _thread
    stop()
    _info.clear()
    _info.update(info)
    try:
        _server = ThreadingHTTPServer(("127.0.0.1", port), _Handler)
    except OSError as error:
        _server = None
        return f"Port {port} is busy ({error.strerror}). Pick another in the add-on's preferences."
    _server.daemon_threads = True
    _thread = threading.Thread(target=_server.serve_forever, name="AssetLibraryLink", daemon=True)
    _thread.start()
    return None


def stop() -> None:
    global _server, _thread
    if _server is not None:
        _server.shutdown()
        _server.server_close()
    _server, _thread = None, None


def running() -> bool:
    return _server is not None
