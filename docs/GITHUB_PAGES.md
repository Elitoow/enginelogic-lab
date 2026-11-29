# GitHub Pages (manual deployment only)

The static site lives in `web-experience/dist/`. It uses relative references and includes the compiled WebAssembly artifact. The manual workflow `.github/workflows/pages.yml` packages only this directory and deploys it when someone explicitly starts the workflow. It has no `push` or `pull_request` trigger.

The public site is available at <https://elitoow.github.io/enginelogic-lab/>. The repository Pages source is set to **GitHub Actions**. Workflow run [46277597457](https://github.com/Elitoow/enginelogic-lab/actions/runs/46277597457) completed successfully on November 29, 2026.

For a later deployment, review `.github/workflows/pages.yml`, then from **Actions** select **Deploy GitHub Pages (manual)** and choose **Run workflow**. This is the only configured deployment path. After a deployment, check the resulting URL, relative favicon/CSS/JS/WASM requests and browser console.

A public Pages site is visible to everyone. The current site passed checks for relative assets, favicon, WASM load, engine controls and restart, simulated sensor fault, and browser console errors/warnings. GitHub-hosted workflow warning: the pinned Pages actions target Node.js 20 and were forced by the runner onto Node.js 24; deployment still succeeded. GitHub documents Pages publishing in its Pages publishing-source guide.
