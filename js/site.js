"use strict";
document.documentElement.classList.add("js-ready");
const menu = document.querySelector(".menu-toggle"),
  links = document.querySelector(".nav-links");
menu?.addEventListener("click", () => {
  const e = "true" !== menu.getAttribute("aria-expanded");
  (menu.setAttribute("aria-expanded", String(e)),
    links.toggleAttribute("data-open", e));
});
const heroVideo = document.querySelector("#hero-video"),
  motionButton = document.querySelector("#motion-toggle"),
  reducedMotion = window.matchMedia("(prefers-reduced-motion: reduce)");
if (heroVideo && motionButton) {
  const e = () => {
    ((motionButton.textContent = heroVideo.paused
      ? "Play"
      : "Pause"),
      motionButton.setAttribute(
        "aria-label",
        heroVideo.paused
          ? "Play silent gameplay preview"
          : "Pause silent gameplay preview",
      ));
  };
  (reducedMotion.matches && heroVideo.pause(),
    heroVideo.addEventListener("play", e),
    heroVideo.addEventListener("pause", e),
    motionButton.addEventListener("click", () => {
      heroVideo.paused ? heroVideo.play().catch(e) : heroVideo.pause();
    }),
    reducedMotion.addEventListener("change", () => {
      reducedMotion.matches && heroVideo.pause();
    }),
    document.addEventListener("visibilitychange", () => {
      document.hidden && heroVideo.pause();
    }),
    e());
}
const filters = [...document.querySelectorAll("[data-filter]")],
  galleryCards = [...document.querySelectorAll("[data-category]")],
  galleryCount = document.querySelector("#gallery-count");
filters.forEach((e) =>
  e.addEventListener("click", () => {
    (filters.forEach((t) => t.setAttribute("aria-pressed", String(t === e))),
      galleryCards.forEach((t) => {
        t.hidden =
          "all" !== e.dataset.filter && t.dataset.category !== e.dataset.filter;
      }),
      galleryCount &&
        (galleryCount.textContent = `${galleryCards.filter((e) => !e.hidden).length} game screens`));
  }),
);
const lightbox = document.querySelector("#lightbox");
if (lightbox) {
  const e = lightbox.querySelector("img"),
    t = lightbox.querySelector("#lightbox-title"),
    o = lightbox.querySelector("#lightbox-caption");
  let r = 0,
    n = [];
  const i = () => {
    const i = n[r];
    ((e.src = i.querySelector("img").src),
      (e.alt = i.querySelector("img").alt),
      (t.textContent = i.dataset.title),
      (o.textContent = i.dataset.caption));
  };
  document.querySelectorAll(".gallery-open").forEach((e) =>
    e.addEventListener("click", () => {
      ((n = [
        ...document.querySelectorAll(
          "[data-category]:not([hidden]) .gallery-open",
        ),
      ]),
        (r = n.indexOf(e)),
        i(),
        lightbox.showModal());
    }),
  );
  const a = (e) => {
    ((r = (r + e + n.length) % n.length), i());
  };
  (lightbox
    .querySelector("[data-close]")
    .addEventListener("click", () => lightbox.close()),
    lightbox
      .querySelector("[data-previous]")
      .addEventListener("click", () => a(-1)),
    lightbox.querySelector("[data-next]").addEventListener("click", () => a(1)),
    lightbox.addEventListener("keydown", (e) => {
      ("ArrowRight" === e.key && (e.preventDefault(), a(1)),
        "ArrowLeft" === e.key && (e.preventDefault(), a(-1)));
    }),
    lightbox.addEventListener("click", (e) => {
      const t = lightbox.getBoundingClientRect();
      e.target === lightbox &&
        (e.clientX < t.left ||
          e.clientX > t.right ||
          e.clientY < t.top ||
          e.clientY > t.bottom) &&
        lightbox.close();
    }));
}
const search = document.querySelector("#docs-search");
if (search) {
  const e = [...document.querySelectorAll("[data-search]")],
    t = document.querySelector("#search-count");
  search.addEventListener("input", () => {
    const o = search.value.trim().toLowerCase().split(/\s+/).filter(Boolean);
    e.forEach((e) => {
      e.hidden = !o.every((t) => e.dataset.search.includes(t));
    });
    const r = e.filter((e) => !e.hidden).length;
    t.textContent = r
      ? `${r} guides`
      : "No guides match. Try “match”, “player”, “build” or “contribute”.";
  });
}
const themeButton = document.querySelector(".theme-toggle");
if (themeButton) {
  const e = () => {
    const e = "dark" === document.documentElement.dataset.theme;
    ((themeButton.innerHTML = e
      ? '<svg viewBox="0 0 24 24" width="20" height="20" fill="none" stroke="currentColor" stroke-width="1.7" aria-hidden="true"><circle cx="12" cy="12" r="4"/><path d="M12 2v2m0 16v2M2 12h2m16 0h2M5 5l1.5 1.5m11 11L19 19M5 19l1.5-1.5m11-11L19 5"/></svg>'
      : '<svg viewBox="0 0 24 24" width="20" height="20" fill="none" stroke="currentColor" stroke-width="1.7" aria-hidden="true"><path d="M20.7 14.2A8.7 8.7 0 0 1 9.8 3.3 8.7 8.7 0 1 0 20.7 14.2Z"/></svg>'),
      (themeButton.title = e ? "Light theme" : "Dark theme"),
      themeButton.setAttribute(
        "aria-label",
        e ? "Switch to light theme" : "Switch to dark theme",
      ),
      document
        .querySelector('meta[name="theme-color"]')
        ?.setAttribute("content", e ? "#161310" : "#ffffff"));
  };
  (themeButton.addEventListener("click", () => {
    const t =
      "dark" === document.documentElement.dataset.theme ? "light" : "dark";
    document.documentElement.dataset.theme = t;
    try {
      localStorage.setItem("fm-site-theme", t);
    } catch {}
    e();
  }),
    e());
}
heroVideo &&
  !reducedMotion.matches &&
  !navigator.connection?.saveData &&
  window.matchMedia("(min-width: 900px)").matches &&
  heroVideo.play().catch(() => {});

// The live star count on "Star on GitHub" buttons, cached for an hour so
// the page asks GitHub at most once an hour per visitor.
const starLinks = [...document.querySelectorAll("[data-stars]")];
if (starLinks.length) {
  const showStars = (stars) => {
    if (!Number.isFinite(stars) || stars <= 0) return;
    starLinks.forEach((link) => {
      let badge = link.querySelector(".count");
      if (!badge) {
        badge = document.createElement("span");
        badge.className = "count";
        link.append(badge);
      }
      badge.textContent = stars.toLocaleString("en");
      badge.setAttribute("aria-label", `${stars} stars`);
    });
  };
  let cached = null;
  try {
    cached = JSON.parse(localStorage.getItem("fm-site-stars") || "null");
  } catch {}
  if (cached && Date.now() - cached.time < 3600000) showStars(cached.stars);
  else
    fetch("https://api.github.com/repos/FlavioMili/Player12")
      .then((response) => (response.ok ? response.json() : null))
      .then((repo) => {
        if (!repo) return;
        showStars(repo.stargazers_count);
        try {
          localStorage.setItem("fm-site-stars", JSON.stringify({ stars: repo.stargazers_count, time: Date.now() }));
        } catch {}
      })
      .catch(() => {});
}
