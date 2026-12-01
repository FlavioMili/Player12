(() => {
  try {
    const saved = localStorage.getItem("fm-site-theme");
    const dark = saved ? saved === "dark" : window.matchMedia("(prefers-color-scheme: dark)").matches;
    if (dark) document.documentElement.dataset.theme = "dark";
  } catch {}
})();
