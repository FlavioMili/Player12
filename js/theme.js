(() => {
  try {
    if (localStorage.getItem("fm-site-theme") === "dark") document.documentElement.dataset.theme = "dark";
  } catch {}
})();
