# ASCII Cam by Refrased

**Your webcam, but ASCII.** Drop a video or turn on your webcam and watch every pixel get retyped live, character by character.

![ASCII Cam](docs/og.jpg)

Free forever. 100% local — nothing is uploaded, ever. No account, no tracking, no build step: one HTML file.

**Live:** https://refrased.dev/ascii

## Download

- **Windows:** [AsciiCamSetup.exe](https://github.com/Refrased/ascii-cam/releases/latest) — extracts the app and opens it, works offline
- **Any OS:** [ascii-cam.zip](https://github.com/Refrased/ascii-cam/releases/latest) — unzip, open `index.html`
- **Or just use it online:** https://refrased.dev/ascii

> Webcam needs a secure context (https or localhost). Uploading a video/image works everywhere, including the offline exe. The exe is unsigned, so Windows SmartScreen may warn — More info → Run anyway.

## Features

- ⌨️ 70-character ramp, gamma + contrast tuned so faces actually read
- 🎨 Colour pixels, mono ASCII, or blocks — detail slider 60–260 columns
- 🔄 Invert + playback speed control, live in your browser
- 📸 Save PNG stills or record WebM video
- 🔒 100% local — your video never leaves your machine

## How it works

Each frame is downscaled to a grid, luminance is computed per cell (`0.2126R + 0.7152G + 0.0722B`), gamma-lifted (`^0.62`), and mapped onto a dense-to-sparse character ramp rendered on canvas. Character cells are ~0.55× as wide as tall, so rows are corrected to keep faces unstretched. The whole app is vanilla JS in a single `index.html` — open it and read it.

## Run locally

```sh
git clone https://github.com/Refrased/ascii-cam
cd ascii-cam
# open index.html, or for webcam:
npx serve .
```

## License

MIT — made by [Refrased](https://refrased.dev)
