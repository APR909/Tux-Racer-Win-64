# Tux Racer browser recreation

A self-contained, static visual recreation inspired by the Tux Racer 0.61 browser page. It was built from the visible page details, not by extracting or analyzing that site's source.

## What it includes

- Responsive landscape game-style scene, menu, Bunny Hill card and race HUD.
- A small canvas-based downhill **visual demo** with keyboard and touch controls, pause/restart, herring counter and a local best-time value.
- A help dialog, fullscreen control, reduced-motion support and a portrait-orientation prompt.
- No build step, package manager, remote scripts, APIs or server-side code.

This is **not** the original browser port or its game engine. The downhill interaction is a lightweight visual prototype and does not reproduce Tux Racer's physics, courses or scoring. The Bunny Hill card uses a PNG conversion of the preview image already in this repository at `data/courses/bunny_hill/preview.rgb`; its original attribution and rights remain with the game and their respective holders. The footer identifies this as an independent recreation.

## Run locally

From the repository root:

```sh
python3 -m http.server 4173 --bind 0.0.0.0 --directory site
```

Then open `http://localhost:4173/`.

## Publish with GitHub Pages

The workflow in `.github/workflows/deploy-pages.yml` uploads this folder directly (no build required) and deploys on pushes to `main`. In the repository's **Settings → Pages**, select **GitHub Actions** as the build and deployment source. The workflow can also be started manually from the Actions tab.

For controls, press **?** or choose **How to play**. Keyboard: arrows steer, Up paddles, Down/Space brakes, E jumps, D + arrows performs a trick, 1–3 changes the camera, P pauses/resumes and Escape quits the run. Touch pads appear during a run on supported small touch devices. Gamepad input is supported when the browser exposes a connected standard-mapped gamepad.
