# Browser reader

This reader turns the course Markdown into a local web book. It renders formulas, code, and figures, and lets you attach a selected passage or figure to a question in your existing conversation. The text and diagrams come from the book files; the review panel is built with Weiv.

## Build and open

Requires Node.js, npm, and Python 3. From the project root:

```sh
npm --prefix reader ci
npm --prefix reader run build
python3 -m http.server 4173 --bind 127.0.0.1 --directory reader/dist
```

Open [the local reader](http://127.0.0.1:4173/) in a browser on this machine. Keep the server running while you read. The build includes Markdown and figure files from this checkout. Rebuild after editing the book.

## Keep review questions in a separate chat

Create a separate Codex chat for reading questions. Select text or code and click **Attach selection**. To ask about a diagram, click **Attach figure** beneath it. Then click **Copy for review chat** and paste the reference into that chat with your question. This keeps course authoring and passage discussion separate.

The panel shows what is attached and keeps it as you move between lessons in the same browser tab. The reference includes the lesson, section, nearby text, a reader link, and a source path. The reader does not send the book or your selection to a model on its own.

The in-app browser also exposes a read-only `read_realtime_premier_passage` tool to the chat that owns its tab. A different Codex chat should use the copied reference; do not assume it can see an attachment in this chat's browser tab.

The reader is local to this machine. To use it from another device, host the static `reader/dist/` folder and protect it appropriately if the book checkout is private.
