# SCINS - Split Co-op is Not Split

A two-player cooperative IDE for the Split music language.

- Left editor: shared view (same for both players)
- Right editor: local view with `Mine` / `Remote` mode
- Transport: public Google Apps Script endpoint backed by an openly shared Google Doc
- Shared transport state: `bpm`, `play/stop`, `count-in`
- Deterministic session clock: shared `startTimeMsUtc` + `beatAnchor`
- Runtime panel: `Run/Stop` command with `{file}` token and live output console
- Directed chat pane: each message is delivered to the other player's inbox
- NES-style controls: dual pulse duties, noise mode/frequency, envelope decay, vibrato, and sweep

## Build

```bash
cd /Users/md/Downloads/Co-Coding/CoopSplitIDE
cmake -S . -B build
cmake --build build -j
```

## Run

Launch the generated app:

```bash
open "build/CoopSplitIDE_artefacts/Cooperative Split IDE.app"
```

Runtime command notes:

- The runtime command field expects a shell command and supports `{file}` as the generated temporary Split source path.
- Example: `split {file}`

## Create a Release Zip (manual GitHub upload)

From the repo root:

```bash
APP="build/CoopSplitIDE_artefacts/Cooperative Split IDE.app"
ZIP="Cooperative-Split-IDE-macOS-$(date +%Y%m%d-%H%M%S).zip"
ditto -c -k --sequesterRsrc --keepParent "$APP" "$ZIP"
```

Then upload that `.zip` file in GitHub: **Releases** -> **Draft a new release** -> **Attach binaries**.

## Sync setup (Google Doc)

1. Create a Google Doc and share it as **Anyone with the link** (Editor if you want anonymous writes).
2. Create a Google Apps Script project (standalone or bound to that doc).
3. Paste the script from `/Users/md/Downloads/Co-Coding/CoopSplitIDE/docs/google-apps-script.md`.
4. Deploy it as a **Web app** with access set to **Anyone**.
5. Copy the `/exec` URL and paste it into the app's `Google bridge URL` field.
6. Run one app instance as `Player A` and another as `Player B`.

If sync feels unstable, redeploy Apps Script with the latest bridge code. The current protocol uses dirty flags to prevent idle clients from overwriting active edits.

## Split language integration

This project is an IDE shell around Split text collaboration. To run/evaluate Split code, wire your existing Split runtime from:

- [https://github.com/maetyu-d/split](https://github.com/maetyu-d/split)

Use the shared and local editor buffers as source inputs to your Split execution pipeline.
