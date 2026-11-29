# GitHub Pages (manual deployment only)

The static site lives in `web-experience/dist/`. It uses relative references and includes the compiled WebAssembly artifact. The manual workflow `.github/workflows/pages.yml` packages only this directory and deploys it when someone explicitly starts the workflow. It has no `push` or `pull_request` trigger.

After the repository exists and the owner has authorized website publication:

1. In repository **Settings → Pages**, set **Build and deployment → Source** to **GitHub Actions**.
2. Review `.github/workflows/pages.yml` and the exact commit-pinned actions.
3. Add a `github-pages` environment protection rule if desired.
4. From **Actions**, select **Deploy GitHub Pages (manual)** and choose **Run workflow**. This is the only configured deployment path.
5. Check the resulting URL, relative favicon/CSS/JS/WASM requests, browser console, and displayed WASM SHA-256 against `docs/RELEASE_AUDIT.md`.

A public Pages site is visible to everyone. The first manual workflow run is not part of this preparation and must occur only after owner authorization. GitHub documents manual/Actions publishing and the Pages source setting in its Pages publishing-source guide.
