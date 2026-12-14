import * as App from "./App.weiv";
import "./App.weiv?weiv-style.css";

const target = document.querySelector("#review-panel");
if (target) App.mount(target, {});

const contentsButton = document.querySelector("#contents-button");
contentsButton?.addEventListener("click", () => {
  const expanded = contentsButton.getAttribute("aria-expanded") === "true";
  contentsButton.setAttribute("aria-expanded", String(!expanded));
  document.querySelector("#contents")?.classList.toggle("expanded", !expanded);
});

for (const image of document.querySelectorAll("article img")) {
  image.classList.add("zoomable");
  image.tabIndex = 0;
  image.setAttribute("role", "link");
  image.setAttribute("aria-label", "Open full-size figure");
  image.title = "Open full-size figure";
  const open = () => window.open(image.currentSrc || image.src, "_blank", "noopener");
  image.addEventListener("click", open);
  image.addEventListener("keydown", event => {
    if (event.key === "Enter" || event.key === " ") {
      event.preventDefault();
      open();
    }
  });
}
