// Serve each unmodified HTML file in a same-origin frame in macOS Safari.
import { createServer } from "node:http";
import { readFileSync } from "node:fs";
import { execFileSync } from "node:child_process";
import { once } from "node:events";

for (const name of ["GABRIEL", "GABRIEL-Historical"]) {
  const html = readFileSync("dist/" + name + ".html");
  const server = createServer((req, res) => {
    res.setHeader("Content-Type", "text/html");
    if (req.url === "/game") return res.end(html);
    if (req.url.startsWith("/result?")) {
      res.end();
      server.emit("result", decodeURIComponent(req.url.slice(8)), req.headers["user-agent"]);
      return;
    }
    res.end(`<!doctype html><style>body{margin:0}iframe{width:844px;height:390px;border:0}</style>
      <iframe src="/game"></iframe><script>
      const frame = document.querySelector("iframe");
      let frames = 0;
      const timer = setInterval(() => {
        const doc = frame.contentDocument;
        const problem = doc.getElementById("message")?.textContent;
        const canvas = doc.getElementById("canvas");
        if (!problem && (!doc.getElementById("wait")?.hidden || !canvas)) return;
        if (!problem && ++frames === 5) {
          const game = frame.contentWindow;
          for (const type of ["keydown", "keyup"]) {
            const key = new game.KeyboardEvent(type, { code: "Enter", key: "Enter", cancelable: true });
            if (game.dispatchEvent(key) && type === "keydown") {
              clearInterval(timer);
              fetch("/result?Enter%20was%20ignored");
              return;
            }
          }
        }
        if (!problem && frames < 16) return;
        clearInterval(timer);
        const gl = canvas?.getContext("webgl2");
        const ready = gl && !gl.isContextLost() && canvas.width > canvas.height && canvas.height > 0;
        fetch("/result?" + encodeURIComponent(problem || (ready ? "ready" : "No landscape WebGL 2 canvas")));
      }, 500);
      </script>`);
  });
  server.listen(0, "127.0.0.1");
  await once(server, "listening");
  const result = once(server, "result", { signal: AbortSignal.timeout(90000) });
  execFileSync("open", ["-a", "Safari", "http://127.0.0.1:" + server.address().port]);
  const [status, agent] = await result;
  console.log(name, agent, "844x390", status);
  server.close();
  server.closeAllConnections();
  if (status !== "ready") process.exitCode = 1;
}
