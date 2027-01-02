# Petit serveur qui bride chaque connexion à 2 Mo/s, comme le font certains sites ; « /libre » ne bride pas
import http.server, os, re, socketserver, time
T = 100 * 1024 * 1024
D = os.urandom(1 << 20) * 100


class S(http.server.BaseHTTPRequestHandler):
    protocol_version = 'HTTP/1.1'

    def log_message(self, *a):
        pass

    def do_HEAD(self):
        self.rep(False)

    def do_GET(self):
        self.rep(True)

    def rep(self, corps):
        a, b = 0, T - 1
        m = re.match(r'bytes=(\d+)-(\d*)', self.headers.get('Range', ''))
        if m:
            a = int(m[1])
            b = int(m[2]) if m[2] else b
        self.send_response(206 if m else 200)
        self.send_header('Accept-Ranges', 'bytes')
        self.send_header('Content-Type', 'application/octet-stream')
        self.send_header('Content-Length', str(b - a + 1))
        self.send_header('ETag', '"cyberos"')
        if m:
            self.send_header('Content-Range', f'bytes {a}-{b}/{T}')
        self.end_headers()
        if not corps:
            return
        p = 64 * 1024
        t = time.perf_counter()
        n = 0
        d = 2 * 1024 * 1024 if 'bride' in self.path else 0
        try:
            while a <= b:
                k = min(p, b - a + 1)
                self.wfile.write(D[a:a + k])
                a += k
                n += k
                if d:
                    r = n / d - (time.perf_counter() - t)
                    if r > 0:
                        time.sleep(r)
        except OSError:
            pass


class H(socketserver.ThreadingMixIn, http.server.HTTPServer):
    daemon_threads = True
    request_queue_size = 128


H(('127.0.0.1', 8899), S).serve_forever()
