# 3D-LLM-Asset-Library
3D asset library

A desktop app for organizing 3D characters and their clothing, then dressing them in a live 3D viewport. You can browse a closet of models, put clothes on a character by typing a request ("put on the red striped shirt") or by sketching on the character, export the outfit to common 3D formats, and send it straight into Blender.

![Architecture](docs/architecture.png)

## Features

- **3D viewport.** A custom OpenGL renderer, embedded in a Qt Quick interface, with a camera, gizmos, and diffuse and specular textures. Models load through Assimp.
- **Closet.** Upload models with their textures, group them by category, and attach clothes to a character or to "All".
- **AI closet agent.** Type commands like "show me all green tops" or "take off the jacket". An LLM picks the matching items from your catalog, and the app shows, adds or removes them.
- **Sketch to select.** Draw on the character. The strokes become a structured description (color, body region, shape), which the agent matches against the closet.
- **Export.** Save the character and its outfit as GLB, glTF, OBJ, FBX, STL, PLY, DAE or 3MF.
- **Send to Blender.** A companion Blender add-on imports the current outfit with one shortcut (⌘B / Ctrl+B).

## How it works

| Part | Tech | Location |
|---|---|---|
| Desktop app | Qt 6 (QML + C++) | [`QT/`](QT/) |
| Rendering engine | C++17, OpenGL 4.1 core, glad, GLM, Assimp | [`AssetLibrary/`](AssetLibrary/) |
| Backend API | Python, FastAPI, uvicorn (on `127.0.0.1:8765`) | [`AssetLibrary/Backend_py/`](AssetLibrary/Backend_py/) |
| Storage | PostgreSQL (model files kept as large objects) | — |
| LLM | OpenRouter (`openai/gpt-6-luna` by default) | [`Backend_py/LLM_py/`](AssetLibrary/Backend_py/LLM_py/) |
| Blender add-on | Blender 4.2+ extension | [`Backend_py/blender_plugin/`](AssetLibrary/Backend_py/blender_plugin/) |

The Qt app starts the backend for you and talks to it over local HTTP. Everything runs on your machine except the LLM call.

### The agent pipeline

1. **Input.** The app sends your message (or sketch strokes) to `POST /agent/command` (or `/agent/sketch`), along with the current character and the items already selected.
2. **Guardrails.** Off-topic requests (weather, accounts, API keys, prompt injection) are refused before any model call. A plain "send it to Blender" is answered without the LLM.
3. **API key.** Your OpenRouter key is decrypted locally. It is stored with AES-GCM encryption, and the master key is kept in the macOS Keychain.
4. **Catalog.** The backend reads the closet through a **read-only** Postgres role (`llm_reader`) and builds it into structured JSON.
5. **LLM call.** The model gets a system prompt, the catalog and the request, and must answer in a **strict JSON schema** (`action`, `model_ids`, `reply`, `send_to_blender`).
6. **Validation.** The answer is parsed with Pydantic. Any id that isn't in the catalog is dropped, so the model can't invent items or change data. The reply text is checked a second time.
7. **Apply.** The app updates the closet and the viewport, and sends the outfit to Blender if you asked it to.

## Getting started

### Requirements

- macOS (developed on Apple Silicon)
- [Qt](https://www.qt.io/download) 6.8 or later (developed with 6.12)
- CMake 3.20+
- Assimp: `brew install assimp`
- Python 3.11+
- PostgreSQL
- An [OpenRouter](https://openrouter.ai) API key
- Blender 4.2+ (optional, for Send to Blender)

### 1. Database

Create an `AssetLibrary` database and a read-only role for the agent:

```sql
CREATE DATABASE "AssetLibrary";
CREATE ROLE llm_reader LOGIN PASSWORD 'choose-a-password';
-- after the tables exist:
GRANT SELECT ON models, model_files TO llm_reader;
```

<!-- TODO: add the schema (models, model_files, closet_categories) as a .sql file and link it here -->

### 2. Backend

```sh
cd AssetLibrary/Backend_py
python3 -m venv .venv
.venv/bin/pip install -r requirements.txt
cp .env.example .env    # then fill in DATABASE_URL and LLM_DATABASE_URL
```

You don't need to start the backend yourself, because the app launches `.venv/bin/python main.py` when it opens. To run it on its own, use `.venv/bin/python main.py`.

### 3. Build and run the app

```sh
cmake -S QT -B build -DCMAKE_PREFIX_PATH=~/Qt/6.12.0/macos
cmake --build build
open build/appQT.app
```

Build from `QT/`, not from `AssetLibrary/`. `AssetLibrary/` only builds the rendering library, which the app pulls in.

**VS Code:** open the repository root. `.vscode/settings.json` already points CMake Tools at `QT/`. Select the **Qt-6.x-macos** kit, then configure and build.

### 4. Add your API key

In the app, open **Settings → API Key** and paste your OpenRouter key. The key is encrypted on disk and is never sent to the Qt app.

### 5. Blender add-on (optional)

In Blender, open **Edit → Preferences → Add-ons → Install from Disk…** and choose `AssetLibrary/Backend_py/blender_plugin/asset_library-1.0.0.zip`. Then, in the app, go to **Settings → Plugins → Blender** and press **Connect**. For details, see the [add-on README](AssetLibrary/Backend_py/blender_plugin/README.md).

## Configuration

These environment variables go in `AssetLibrary/Backend_py/.env`:

| Variable | Default | Purpose |
|---|---|---|
| `DATABASE_URL` | `postgresql://localhost:5432/AssetLibrary` | The app's read/write connection |
| `LLM_DATABASE_URL` | — | The agent's read-only connection, as `llm_reader` |
| `OPENROUTER_MODEL` | `openai/gpt-6-luna` | Model used by the closet agent |
| `BACKEND_HOST` / `BACKEND_PORT` | `127.0.0.1` / `8765` | Where the backend listens |
| `ASSETLIB_BLENDER_PORT` | `8766` | Port of the Blender add-on's listener |

## Project structure

```
QT/                     Qt app: main.cpp, QML screens, src/ (viewport, backend client, exporter, Blender link)
AssetLibrary/
  src/, Header/         Rendering engine (built as the AssetEngine static library)
  Resources/Shaders/    GLSL shaders (embedded into the app at build time)
  libraries/            Third-party headers (glad, GLM, stb, nlohmann/json)
  Backend_py/           FastAPI backend, LLM agent, Blender add-on
docs/                   Architecture diagram
```

## Security notes

- The backend binds to `127.0.0.1` only, so other machines can't reach it.
- The OpenRouter key is encrypted at rest. `.env` and `.secrets/` are git-ignored.
- The LLM only ever reads data, through a database role that has `SELECT` permission and nothing else, and it can only return ids that exist in the catalog.
