import { copyFile, mkdir, readFile, readdir, writeFile } from "node:fs/promises";
import { posix as path } from "node:path";
import { fileURLToPath } from "node:url";
import MarkdownIt from "markdown-it";
import hljs from "highlight.js";
import { renderMermaidSVG } from "beautiful-mermaid";
import texmath from "markdown-it-texmath";
import katex from "katex";

const root = fileURLToPath(new URL("..", import.meta.url));
const out = fileURLToPath(new URL("./dist/", import.meta.url));
async function listFiles(dir = root) {
  const result = [];
  for (const item of await readdir(dir, { withFileTypes: true })) {
    if (item.name.startsWith(".") || ["reader", "node_modules"].includes(item.name)) continue;
    const full = path.join(dir, item.name);
    if (item.isDirectory()) result.push(...await listFiles(full));
    else if (item.isFile()) result.push(path.relative(root, full));
  }
  return result;
}
const files = new Set([...await listFiles(), "reader/README.md"]);
const docs = [...files].filter(file => file.endsWith(".md"));
const escape = MarkdownIt().utils.escapeHtml;
const outputPath = file => file === "README.md" ? "index.html" : file.replace(/\.md$/, ".html");
const href = file => "/" + outputPath(file).split("/").map(encodeURIComponent).join("/");
const sourceUrl = file => "/source/" + file.split("/").map(encodeURIComponent).join("/") + ".html";
const slug = value => value.toLowerCase().replace(/[^\p{L}\p{N}\s_-]/gu, "").trim().replace(/\s+/g, "-");
const markdown = new MarkdownIt({ html: false }).use(texmath, { engine: katex, delimiters: "dollars" });
const chapterPaths = docs.filter(file => /^course\/\d+[^/]*\/README\.md$/.test(file)).sort();
const titleOf = text => text.match(/^# (.+)$/m)?.[1] || "";
const documents = new Map(await Promise.all(docs.map(async file => [file, await readFile(path.join(root, file), "utf8")])));
const chapters = chapterPaths.map(file => ({
  file,
  title: titleOf(documents.get(file)),
  lessons: docs.filter(lesson => path.dirname(lesson) === path.dirname(file) && /^\d+-/.test(path.basename(lesson))).sort(),
}));
const lessons = chapters.flatMap(chapter => chapter.lessons);

function resolveLink(value, source) {
  if (!value || /^(?:[a-z][a-z+.-]*:|\/\/|#)/i.test(value)) return value;
  const [, name, suffix = ""] = value.match(/^([^?#]*)(.*)$/);
  const relative = decodeURIComponent(name);
  const target = path.normalize(path.join(path.dirname(source), relative));
  if (files.has(target)) return href(target) + suffix;
  if (files.has(path.join(target, "README.md"))) return href(path.join(target, "README.md")) + suffix;
  return value;
}

markdown.core.ruler.push("reader_links", state => {
  for (const block of state.tokens) {
    for (const token of block.children || []) {
      const attr = token.type === "link_open" ? "href" : token.type === "image" ? "src" : null;
      if (attr) token.attrSet(attr, resolveLink(token.attrGet(attr), state.env.file));
    }
  }
});

markdown.core.ruler.push("reader_anchors", state => {
  const headings = new Map();
  for (const [index, token] of state.tokens.entries()) {
    if (token.type === "heading_open") {
      const base = slug(state.tokens[index + 1].children.map(child => child.content).join("")) || "section";
      const count = headings.get(base) || 0;
      headings.set(base, count + 1);
      token.attrSet("id", count ? base + "-" + count : base);
    }
    if (token.map && !token.hidden && ["paragraph_open", "list_item_open", "heading_open", "table_open"].includes(token.type)) {
      if (token.type !== "heading_open") token.attrSet("id", "passage-" + (token.map[0] + 1));
      token.attrSet("data-line", token.map[0] + 1);
      token.attrSet("data-end-line", token.map[1]);
    }
  }
});

const renderImage = markdown.renderer.rules.image;
markdown.renderer.rules.image = (tokens, index, options, env, renderer) => {
  const token = tokens[index];
  const image = renderImage(tokens, index, options, env, renderer);
  return image + '<button type="button" class="attach-figure" data-figure="' + escape(token.attrGet("src")) +
    '" aria-label="Attach figure: ' + escape(token.content) + '">Attach figure</button>';
};

markdown.renderer.rules.fence = (tokens, index) => {
  const { info, content, map: [start, end] } = tokens[index];
  const type = info.trim().split(/\s+/)[0];
  const attributes = 'id="passage-' + (start + 1) + '" data-line="' + (start + 1) + '" data-end-line="' + end + '"';
  if (type === "mermaid") {
    const prefix = "diagram-" + (start + 1) + "-";
    const svg = renderMermaidSVG(content, { bg: "#fffdf7", fg: "#17382d", accent: "#287455", font: "system-ui" })
      .replace(/\bid="([^"]+)"/g, (_, id) => 'id="' + prefix + id + '"')
      .replace(/url\(#([^)]+)\)/g, (_, id) => 'url(#' + prefix + id + ')');
    return '<figure ' + attributes + '>' + svg + '<figcaption><button type="button" class="attach-figure" data-diagram>Attach figure</button></figcaption><template>' + escape(content) + '</template></figure>';
  }
  const code = type && hljs.getLanguage(type) ? hljs.highlight(content, { language: type }).value : escape(content);
  return '<pre ' + attributes + '><code class="hljs">' + code + '</code></pre>\n';
};

function link(file, label, current) {
  return '<a href="' + href(file) + '"' + (file === current ? ' aria-current="page"' : "") + '>' + escape(label) + "</a>";
}

function sourcePage(file, content) {
  const lines = content.split("\n").map((line, index) => `<div id="L${index + 1}"><a href="#L${index + 1}">${index + 1}</a><span>${escape(line) || " "}</span></div>`).join("\n");
  return `<!doctype html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>${escape(file)} | Source</title><style>
    body{margin:0;padding:1rem;background:#fbfcf9;color:#172923;font:14px/1.55 ui-monospace,monospace}
    header{font:16px/1.5 system-ui;margin-bottom:1rem}a{color:#176144}pre{overflow:auto}pre div{display:flex;white-space:pre}pre div:target{background:#fff0cf}pre a{display:inline-block;min-width:4rem;padding-right:1rem;text-align:right;color:#667b72;text-decoration:none;user-select:none}pre span{padding-right:2rem}
  </style></head><body><header><a href="${href(file)}">Back to reader</a> · ${escape(file)}</header><pre>${lines}</pre></body></html>`;
}

function page(file) {
  const chapter = chapters.find(item => file === item.file || item.lessons.includes(file));
  const index = lessons.indexOf(file);
  const title = titleOf(documents.get(file));
  const chapterNumber = chapter ? chapters.indexOf(chapter) + 1 : "";
  const lessonNumber = chapter && index >= 0 ? chapterNumber + "." + (chapter.lessons.indexOf(file) + 1) : "";
  const nav = chapters.map((item, i) => '<details' + (item === chapter ? " open" : "") + '><summary>' +
    escape(item.title.replace(/^Unit \d+\s*(?:[—–:]|-)\s*/i, "").replace(/: checkpoint$/i, "")) + '</summary><div>' +
    link(item.file, "Unit " + (i + 1) + " overview", file) +
    item.lessons.map(lesson => link(lesson, titleOf(documents.get(lesson)).replace(/^\d+\.\d+\s*[—–-]?\s*/, ""), file)).join("") +
    '</div></details>').join("");
  const pageNav = index < 0 ? "" : '<nav class="pagination" aria-label="Lesson navigation">' +
    (index > 0 ? link(lessons[index - 1], "Previous lesson", file) : "<span></span>") +
    (index + 1 < lessons.length ? link(lessons[index + 1], "Next lesson", file) : "") + '</nav>';
  const content = markdown.render(documents.get(file), { file });
  return `<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>${escape(file === "README.md" ? title : title + " | Real-Time Premier")}</title>
<link rel="stylesheet" href="/reader-assets/style.css">
<link rel="stylesheet" href="/reader-assets/katex.min.css">
<link rel="stylesheet" href="/reader-assets/app.css">
<script type="module" src="/reader-assets/app.js"></script>
</head>
<body>
<a class="skip" href="#reading">Skip to reading</a>
<header class="top"><a class="brand" href="/"><span aria-hidden="true">▦</span> Real-Time Premier</a><button id="contents-button" type="button" aria-controls="contents" aria-expanded="false">Contents</button><a class="github" href="${sourceUrl(file)}">Markdown source</a></header>
<div class="layout">
<nav id="contents" aria-label="Course contents"><p class="nav-label">Course contents</p>${link("CURRICULUM.md", "Curriculum", file)}${nav}${link("GLOSSARY.md", "Glossary", file)}</nav>
<main id="reading">
${chapter ? `<p class="chapter">${link(chapter.file, "Unit " + chapterNumber, file)}${lessonNumber ? " / Lesson " + lessonNumber : ""}</p>` : ""}
<article data-title="${escape(title)}" data-lesson="${lessonNumber}" data-source="${sourceUrl(file)}">${content}</article>
${pageNav}
</main>
<div id="review-panel"></div>
</div>
</body>
</html>`;
}

for (const file of files) {
  const output = path.join(out, outputPath(file));
  await mkdir(path.dirname(output), { recursive: true });
  if (documents.has(file)) {
    await writeFile(output, page(file));
    const source = path.join(out, "source", file + ".html");
    await mkdir(path.dirname(source), { recursive: true });
    await writeFile(source, sourcePage(file, documents.get(file)));
  } else await copyFile(path.join(root, file), output);
}
await mkdir(path.join(out, "reader-assets"), { recursive: true });
await copyFile(new URL("style.css", import.meta.url), path.join(out, "reader-assets/style.css"));
await copyFile(new URL("./node_modules/katex/dist/katex.min.css", import.meta.url), path.join(out, "reader-assets/katex.min.css"));
const fontDir = path.join(out, "reader-assets/fonts");
await mkdir(fontDir, { recursive: true });
for (const font of await readdir(new URL("./node_modules/katex/dist/fonts/", import.meta.url))) {
  await copyFile(new URL("./node_modules/katex/dist/fonts/" + font, import.meta.url), path.join(fontDir, font));
}
console.log(`Built ${lessons.length} lessons in ${chapters.length} units and ${docs.length - lessons.length} supporting pages.`);
